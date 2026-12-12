/// @file rest_api.cppm
/// @brief REST API router, HTTP/1.1 request/response types, and `HttpServer` interface
///        for exposing the `shapes` module over HTTP.

module;

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

export module rest_api;

import shapes;
import trace;

namespace rest::detail {

inline std::string to_lower(std::string_view sv) {
    std::string out;
    out.reserve(sv.size());
    for (unsigned char ch : sv) {
        out.push_back(static_cast<char>(std::tolower(ch)));
    }
    return out;
}

inline std::string escape_json(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char ch : s) {
        if (ch == '"' || ch == '\\') {
            out.push_back('\\');
        }
        out.push_back(ch);
    }
    return out;
}

inline std::string json_error(std::string_view msg) {
    return "{\"error\":\"" + escape_json(msg) + "\"}";
}

/// Locates the first non-whitespace character of the value for `"key": <value>`.
inline std::size_t find_json_value_start(std::string_view json, std::string_view key) {
    const std::string needle = "\"" + std::string(key) + "\"";
    std::size_t pos = 0;
    while ((pos = json.find(needle, pos)) != std::string_view::npos) {
        std::size_t i = pos + needle.size();
        while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i]))) {
            ++i;
        }
        if (i < json.size() && json[i] == ':') {
            ++i;
            while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i]))) {
                ++i;
            }
            return i;
        }
        pos += needle.size();
    }
    return std::string_view::npos;
}

inline std::optional<std::string> extract_json_string(std::string_view json, std::string_view key) {
    const std::size_t start = find_json_value_start(json, key);
    if (start == std::string_view::npos || start >= json.size() || json[start] != '"') {
        return std::nullopt;
    }
    std::size_t end = start + 1;
    while (end < json.size() && json[end] != '"') {
        if (json[end] == '\\' && end + 1 < json.size()) {
            end += 2;
        } else {
            ++end;
        }
    }
    if (end >= json.size()) {
        return std::nullopt;
    }
    return std::string(json.substr(start + 1, end - start - 1));
}

inline std::optional<double> extract_json_number(std::string_view json, std::string_view key) {
    const std::size_t start = find_json_value_start(json, key);
    if (start == std::string_view::npos || start >= json.size()) {
        return std::nullopt;
    }
    const std::string tail(json.substr(start));
    char* end_ptr = nullptr;
    const double val = std::strtod(tail.c_str(), &end_ptr);
    if (end_ptr == tail.c_str()) {
        return std::nullopt;
    }
    return val;
}

inline std::optional<std::uint64_t> parse_id_suffix(std::string_view path, std::string_view prefix) {
    if (!path.starts_with(prefix) || path.size() <= prefix.size()) {
        return std::nullopt;
    }
    const std::string_view id_part = path.substr(prefix.size());
    std::uint64_t id = 0;
    for (char ch : id_part) {
        if (ch < '0' || ch > '9') {
            return std::nullopt;
        }
        id = id * 10 + static_cast<std::uint64_t>(ch - '0');
    }
    return id;
}

/// Prepends `"id":<id>` to a serialized shape JSON object.
inline std::string with_id(std::uint64_t id, const std::string& shape_json) {
    if (!shape_json.empty() && shape_json.front() == '{') {
        return "{\"id\":" + std::to_string(id) + "," + shape_json.substr(1);
    }
    return shape_json;
}

/// Parses a JSON payload and constructs the corresponding `Figure` via `FigureFactory`.
inline std::unique_ptr<shapes::Figure> create_figure_from_json(std::string_view body) {
    const auto type_opt = extract_json_string(body, "type");
    if (!type_opt) {
        throw std::invalid_argument("Missing or invalid string field 'type'");
    }

    const std::string type = to_lower(*type_opt);
    if (type == "rectangle") {
        const auto w = extract_json_number(body, "width");
        const auto h = extract_json_number(body, "height");
        if (!w || !h) {
            throw std::invalid_argument("Rectangle requires numeric fields 'width' and 'height'");
        }
        if (*w < 0.0 || *h < 0.0) {
            throw std::invalid_argument("Rectangle dimensions must be non-negative");
        }
        return shapes::FigureFactory::create(shapes::FigureType::Rectangle, {*w, *h});
    }
    if (type == "triangle") {
        const auto a = extract_json_number(body, "a");
        const auto b = extract_json_number(body, "b");
        const auto c = extract_json_number(body, "c");
        if (!a || !b || !c) {
            throw std::invalid_argument("Triangle requires numeric fields 'a', 'b', and 'c'");
        }
        auto fig = shapes::FigureFactory::create(shapes::FigureType::Triangle, {*a, *b, *c});
        // Validate triangle inequality eagerly so invalid payloads return HTTP 400.
        [[maybe_unused]] const double check_area = fig->area();
        return fig;
    }
    if (type == "circle") {
        const auto r = extract_json_number(body, "radius");
        if (!r) {
            throw std::invalid_argument("Circle requires numeric field 'radius'");
        }
        if (*r < 0.0) {
            throw std::invalid_argument("Circle radius must be non-negative");
        }
        return shapes::FigureFactory::create(shapes::FigureType::Circle, {*r});
    }

    throw std::invalid_argument("Unsupported shape type: " + *type_opt);
}

inline std::string status_text(int code) {
    switch (code) {
        case 200: return "OK";
        case 201: return "Created";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        default:  return "Internal Server Error";
    }
}

} // namespace rest::detail

export namespace rest {

/// @brief Parsed HTTP/1.1 request passed to `RestApi::handle_request()`.
struct HttpRequest {
    std::string method;  ///< HTTP verb (e.g., `"GET"`, `"POST"`, `"DELETE"`).
    std::string path;    ///< Request path without query string (e.g., `"/shapes/1"`).
    std::string body;    ///< Raw request body payload (typically JSON).
};

/// @brief HTTP/1.1 response produced by `RestApi::handle_request()`.
struct HttpResponse {
    int status{200};                             ///< HTTP status code.
    std::string content_type{"application/json"}; ///< MIME type for `Content-Type` header.
    std::string body;                            ///< Response body payload.

    /// @brief Serializes this response into a complete HTTP/1.1 wire message.
    /// @return Wire-formatted HTTP response string.
    std::string serialize() const {
        trace::log_call();
        std::ostringstream oss;
        oss << "HTTP/1.1 " << status << ' ' << detail::status_text(status) << "\r\n"
            << "Content-Type: " << content_type << "\r\n"
            << "Content-Length: " << body.size() << "\r\n"
            << "Connection: close\r\n"
            << "\r\n"
            << body;
        return oss.str();
    }
};

/// @brief Parses a raw HTTP/1.1 request message into an `HttpRequest`.
/// @param raw Complete HTTP request bytes (request line, headers, and optional body).
/// @return Parsed `HttpRequest`, or `std::nullopt` if the request line is malformed.
inline std::optional<HttpRequest> parse_http_request(std::string_view raw) {
    trace::log_call();
    const std::size_t line_end = raw.find("\r\n");
    if (line_end == std::string_view::npos) {
        return std::nullopt;
    }

    const std::string_view req_line = raw.substr(0, line_end);
    const std::size_t sp1 = req_line.find(' ');
    if (sp1 == std::string_view::npos) {
        return std::nullopt;
    }
    const std::size_t sp2 = req_line.find(' ', sp1 + 1);
    if (sp2 == std::string_view::npos) {
        return std::nullopt;
    }

    HttpRequest req;
    req.method = std::string(req_line.substr(0, sp1));
    std::string_view full_path = req_line.substr(sp1 + 1, sp2 - sp1 - 1);
    if (const std::size_t q = full_path.find('?'); q != std::string_view::npos) {
        full_path = full_path.substr(0, q);
    }
    req.path = std::string(full_path);

    if (const std::size_t hdr_end = raw.find("\r\n\r\n"); hdr_end != std::string_view::npos) {
        req.body = std::string(raw.substr(hdr_end + 4));
    }
    return req;
}

/// @brief In-memory REST API router for creating, querying, calculating, and deleting shapes.
class RestApi {
public:
    /// @brief Dispatches an `HttpRequest` to the matching REST endpoint.
    /// @param req Parsed HTTP request.
    /// @return `HttpResponse` with JSON body and appropriate HTTP status code.
    HttpResponse handle_request(const HttpRequest& req) {
        trace::log_call();

        if (req.method == "GET" && req.path == "/health") {
            return {200, "application/json", "{\"status\":\"ok\"}"};
        }

        if (req.method == "GET" && req.path == "/shapes") {
            std::ostringstream oss;
            oss << '[';
            bool first = true;
            for (const auto& [id, fig] : store_) {
                if (!first) {
                    oss << ',';
                }
                first = false;
                oss << detail::with_id(id, fig->to_json());
            }
            oss << ']';
            return {200, "application/json", oss.str()};
        }

        if (req.method == "POST" && req.path == "/shapes") {
            try {
                auto fig = detail::create_figure_from_json(req.body);
                const std::uint64_t id = next_id_++;
                const std::string json = detail::with_id(id, fig->to_json());
                store_.emplace(id, std::move(fig));
                return {201, "application/json", json};
            } catch (const std::invalid_argument& e) {
                return {400, "application/json", detail::json_error(e.what())};
            }
        }

        if (req.method == "POST" && req.path == "/shapes/calculate") {
            try {
                auto fig = detail::create_figure_from_json(req.body);
                return {200, "application/json", fig->to_json()};
            } catch (const std::invalid_argument& e) {
                return {400, "application/json", detail::json_error(e.what())};
            }
        }

        if (const auto id = detail::parse_id_suffix(req.path, "/shapes/")) {
            if (req.method == "GET") {
                const auto it = store_.find(*id);
                if (it == store_.end()) {
                    return {404, "application/json", detail::json_error("Shape not found")};
                }
                return {200, "application/json", detail::with_id(*id, it->second->to_json())};
            }
            if (req.method == "DELETE") {
                if (store_.erase(*id) == 0) {
                    return {404, "application/json", detail::json_error("Shape not found")};
                }
                return {200, "application/json",
                        "{\"deleted\":true,\"id\":" + std::to_string(*id) + "}"};
            }
            return {405, "application/json", detail::json_error("Method not allowed")};
        }

        return {404, "application/json", detail::json_error("Endpoint not found")};
    }

private:
    std::uint64_t next_id_{1};
    std::map<std::uint64_t, std::unique_ptr<shapes::Figure>> store_;
};

/// @brief Minimal single-threaded HTTP/1.1 server bound to `127.0.0.1` serving `RestApi`.
class HttpServer {
public:
    /// @brief Constructs an HTTP server configured to listen on the given loopback port.
    /// @param port TCP port on `127.0.0.1` (defaults to `8080`).
    explicit HttpServer(std::uint16_t port = 8080)
        : port_(port) {
        trace::log_call();
    }

    /// @brief Binds the TCP socket and enters the blocking request-handling loop.
    /// @throws std::runtime_error If socket creation, binding, or listening fails.
    void run();

private:
    std::uint16_t port_;
    RestApi api_;
};

} // namespace rest
