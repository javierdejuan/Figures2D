/// @file trace.cppm
/// @brief Lightweight runtime function-call tracing module using C++23 `if !consteval`
///        and `std::source_location`.

module;

#include <chrono>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <ostream>
#include <source_location>
#include <string>
#include <string_view>

export module trace;

namespace trace::detail {

inline std::ostream* output = &std::clog;
inline bool enabled = false;

constexpr std::string_view kColorReset  = "\x1b[0m";
constexpr std::string_view kColorGreen  = "\x1b[32m";
constexpr std::string_view kColorYellow = "\x1b[33m";
constexpr std::string_view kColorCyan   = "\x1b[36m";

/// Extracts the basename from a full or relative file path.
constexpr std::string_view short_filename(std::string_view path) noexcept {
    const std::size_t pos = path.find_last_of("/\\");
    return pos == std::string_view::npos ? path : path.substr(pos + 1);
}

/// Formats the current local wall-clock time as `YYYY-MM-DD HH:MM:SS.mmm`.
/// Uses `std::snprintf` instead of `<format>` to avoid MinGW GCC module COMDAT conflicts.
inline std::string current_timestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count() % 1000;
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm local_tm{};
#ifdef _WIN32
    localtime_s(&local_tm, &tt);
#else
    localtime_r(&tt, &local_tm);
#endif
    char buf[32];
    const int n = std::snprintf(
        buf,
        sizeof(buf),
        "%04d-%02d-%02d %02d:%02d:%02d.%03lld",
        local_tm.tm_year + 1900,
        local_tm.tm_mon + 1,
        local_tm.tm_mday,
        local_tm.tm_hour,
        local_tm.tm_min,
        local_tm.tm_sec,
        static_cast<long long>(ms < 0 ? ms + 1000 : ms)
    );
    return n > 0 ? std::string(buf, static_cast<std::size_t>(n)) : std::string{};
}

} // namespace trace::detail

export namespace trace {

/// @brief Enables or disables runtime trace logging globally.
/// @param enable Pass `true` to emit trace lines, `false` to silence them.
inline void set_enabled(bool enable) noexcept {
    detail::enabled = enable;
}

/// @brief Returns whether runtime trace logging is currently enabled.
/// @return `true` if tracing is enabled, `false` otherwise.
inline bool is_enabled() noexcept {
    return detail::enabled;
}

/// @brief Sets the destination stream for trace output (defaults to `&std::clog`).
/// @param stream Pointer to the output stream, or `nullptr` to suppress output.
inline void set_stream(std::ostream* stream) noexcept {
    detail::output = stream;
}

/// @brief Returns the current destination stream for trace output.
/// @return Pointer to the active output stream (may be `nullptr`).
inline std::ostream* get_stream() noexcept {
    return detail::output;
}

/// @brief Configures tracing from command-line arguments.
/// @details Enables tracing if `-v` or `--verbose` is present; disables it otherwise.
/// @param argc Argument count passed to `main`.
/// @param argv Argument vector passed to `main`.
/// @return `true` if verbose tracing was enabled, `false` otherwise.
inline bool configure_from_args(int argc, const char* const* argv) noexcept {
    bool verbose = false;
    for (int i = 1; i < argc; ++i) {
        if (argv != nullptr && argv[i] != nullptr) {
            const std::string_view arg{argv[i]};
            if (arg == "-v" || arg == "--verbose") {
                verbose = true;
                break;
            }
        }
    }
    set_enabled(verbose);
    return verbose;
}

/// @brief Emits a colored trace line for the calling function when evaluated at runtime.
/// @details A no-op during constant evaluation (`consteval`), preserving `constexpr` callers.
/// @param loc Caller source location captured automatically via default argument.
constexpr void log_call(
    const std::source_location loc = std::source_location::current()) noexcept {
    if !consteval {
        if (detail::enabled && detail::output != nullptr) {
            try {
                *detail::output << detail::kColorYellow << "[TRACE]" << detail::kColorReset
                                << ' '
                                << detail::kColorCyan << '[' << detail::current_timestamp() << ']'
                                << detail::kColorReset
                                << " [" << detail::kColorGreen
                                << detail::short_filename(loc.file_name())
                                << detail::kColorReset
                                << ':' << loc.line() << "] "
                                << loc.function_name() << '\n';
                detail::output->flush();
            } catch (...) {
                // Tracing must never break callers marked noexcept.
            }
        }
    }
}

} // namespace trace
