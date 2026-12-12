/// @file main.cpp
/// @brief Entry point for the Shapes REST API server.
/// @details Supported CLI flags:
///          - `-v`, `--verbose`: enable colored runtime function-call tracing.
///          - `-p <port>`, `--port <port>`: TCP port on `127.0.0.1` (default `8080`).

#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>

import rest_api;
import trace;

int main(int argc, char* argv[]) {
    trace::configure_from_args(argc, argv);
    trace::log_call();

    std::uint16_t port = 8080;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg{argv[i]};
        if ((arg == "--port" || arg == "-p") && i + 1 < argc) {
            const long parsed = std::strtol(argv[++i], nullptr, 10);
            if (parsed > 0 && parsed <= 65535) {
                port = static_cast<std::uint16_t>(parsed);
            } else {
                std::cerr << "Invalid port: " << argv[i] << '\n';
                return 1;
            }
        }
    }

    try {
        rest::HttpServer server(port);
        server.run();
    } catch (const std::exception& e) {
        std::cerr << "Server error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
