/// @file rest_api.cpp
/// @brief Platform socket implementation of `rest::HttpServer::run()`.
/// @note Kept in a separate module implementation unit so `<winsock2.h>` and
///       Windows headers never leak into the `rest_api` module interface.

module;

// Include C++ standard headers before <winsock2.h> so MinGW's extern "C"
// blocks in <winnt.h> do not alter C++ stdlib declarations.
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

module rest_api;

import trace;

namespace {

#ifdef _WIN32
using SocketHandle = SOCKET;
constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
inline void close_socket(SocketHandle s) { closesocket(s); }
#else
using SocketHandle = int;
constexpr SocketHandle kInvalidSocket = -1;
inline void close_socket(SocketHandle s) { close(s); }
#endif

/// Extracts the numeric `Content-Length` header value (case-insensitive), or `0` if absent.
std::size_t parse_content_length(std::string_view headers) {
    const std::string lower = rest::detail::to_lower(headers);
    const std::string_view key = "content-length:";
    const std::size_t pos = lower.find(key);
    if (pos == std::string::npos) {
        return 0;
    }
    std::size_t i = pos + key.size();
    while (i < lower.size() && (lower[i] == ' ' || lower[i] == '\t')) {
        ++i;
    }
    return static_cast<std::size_t>(std::strtoull(lower.c_str() + i, nullptr, 10));
}

/// Reads a single HTTP request from `client_fd`, dispatches it to `api`, and writes the response.
void handle_client(SocketHandle client_fd, rest::RestApi& api) {
    trace::log_call();
    std::string raw;
    char buf[4096];
    std::size_t header_end = std::string::npos;
    std::size_t content_length = 0;

    while (true) {
        const int n = recv(client_fd, buf, static_cast<int>(sizeof(buf)), 0);
        if (n <= 0) {
            break;
        }
        raw.append(buf, static_cast<std::size_t>(n));
        if (header_end == std::string::npos) {
            header_end = raw.find("\r\n\r\n");
            if (header_end != std::string::npos) {
                content_length = parse_content_length(
                    std::string_view(raw).substr(0, header_end));
            }
        }
        if (header_end != std::string::npos &&
            raw.size() >= header_end + 4 + content_length) {
            break;
        }
    }

    const auto req = rest::parse_http_request(raw);
    const rest::HttpResponse resp = req
        ? api.handle_request(*req)
        : rest::HttpResponse{400, "application/json", rest::detail::json_error("Malformed HTTP request")};

    const std::string wire = resp.serialize();
    std::size_t sent = 0;
    while (sent < wire.size()) {
        const int n = send(client_fd, wire.data() + sent,
                           static_cast<int>(wire.size() - sent), 0);
        if (n <= 0) {
            break;
        }
        sent += static_cast<std::size_t>(n);
    }
}

} // namespace

namespace rest {

void HttpServer::run() {
    trace::log_call();
#ifdef _WIN32
    WSADATA wsa_data{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
#endif
    const SocketHandle server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == kInvalidSocket) {
#ifdef _WIN32
        WSACleanup();
#endif
        throw std::runtime_error("Failed to create socket");
    }

    const int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(port_);

    if (bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        close_socket(server_fd);
#ifdef _WIN32
        WSACleanup();
#endif
        throw std::runtime_error("Failed to bind to port " + std::to_string(port_));
    }

    if (listen(server_fd, 16) != 0) {
        close_socket(server_fd);
#ifdef _WIN32
        WSACleanup();
#endif
        throw std::runtime_error("Failed to listen on socket");
    }

    std::cout << "Shapes REST API listening on http://127.0.0.1:" << port_ << '\n'
              << "Endpoints:\n"
              << "  GET    /health\n"
              << "  GET    /shapes\n"
              << "  POST   /shapes\n"
              << "  GET    /shapes/{id}\n"
              << "  DELETE /shapes/{id}\n"
              << "  POST   /shapes/calculate\n"
              << std::flush;

    while (true) {
        const SocketHandle client_fd = accept(server_fd, nullptr, nullptr);
        if (client_fd == kInvalidSocket) {
            continue;
        }
        handle_client(client_fd, api_);
        close_socket(client_fd);
    }
}

} // namespace rest
