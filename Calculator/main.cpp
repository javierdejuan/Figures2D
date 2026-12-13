/// @file main.cpp
/// @brief CLI calculator demonstrating the Visitor pattern (`EvalVisitor` and `AstPrintVisitor`).
/// @details Usage:
///          - `Calculator "2+5 * ( 3 - 4/6 )"` (evaluates a single expression and prints its AST)
///          - `Calculator` (interactive REPL mode; type `quit` or `exit` to stop)
///          - Add `-v` or `--verbose` to enable colored runtime function-call tracing.

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>

import calculator;
import trace;

namespace {

void process_expression(std::string_view expr_text) {
    trace::log_call();
    try {
        const auto ast = calc::parse_expression(expr_text);

        calc::AstPrintVisitor printer;
        calc::EvalVisitor evaluator;

        std::cout << "Expression: " << expr_text << "\n\n"
                  << "AST:\n" << printer.render(*ast) << '\n'
                  << "Result: " << std::setprecision(12) << evaluator.evaluate(*ast) << '\n';
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
    }
}

} // namespace

int main(int argc, char* argv[]) {
    trace::configure_from_args(argc, argv);
    trace::log_call();

    std::string cli_expr;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg{argv[i]};
        if (arg == "-v" || arg == "--verbose") {
            continue;
        }
        if (!cli_expr.empty()) {
            cli_expr.push_back(' ');
        }
        cli_expr.append(arg);
    }

    if (!cli_expr.empty()) {
        process_expression(cli_expr);
        return 0;
    }

    std::cout << "Visitor Pattern Calculator (type 'quit' to exit)\n";
    std::string line;
    while (true) {
        std::cout << "\n> " << std::flush;
        if (!std::getline(std::cin, line)) {
            break;
        }
        if (line == "quit" || line == "exit") {
            break;
        }
        if (line.empty()) {
            continue;
        }
        process_expression(line);
    }

    return 0;
}
