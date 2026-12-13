/// @file calculator.cppm
/// @brief Arithmetic expression parser, AST hierarchy, and GoF Visitor
/// implementations
///        (`EvalVisitor` for evaluation and `AstPrintVisitor` for tree
///        visualization).

module;

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

export module calculator;

import trace;

export namespace calc {

struct NumberExpr;
struct UnaryExpr;
struct BinaryExpr;

/// @brief Abstract Visitor interface for traversing expression AST nodes.
class ExprVisitor {
public:
  virtual ~ExprVisitor() = default;

  /// @brief Visits a numeric literal leaf node.
  virtual void visit(const NumberExpr &expr) = 0;

  /// @brief Visits a unary operator node (`+x`, `-x`).
  virtual void visit(const UnaryExpr &expr) = 0;

  /// @brief Visits a binary operator node (`+`, `-`, `*`, `/`, `^`).
  virtual void visit(const BinaryExpr &expr) = 0;
};

/// @brief Abstract Element base class for all AST expression nodes.
struct Expr {
  virtual ~Expr() = default;

  /// @brief Dispatches to the matching `ExprVisitor::visit()` overload (double
  /// dispatch).
  /// @param visitor Concrete visitor to apply to this node.
  virtual void accept(ExprVisitor &visitor) const = 0;

  /// @brief Streams an inline representation of this expression node.
  virtual void print(std::ostream &os) const = 0;

  /// @brief Streams any `Expr` polymorphically via `print()`.
  friend std::ostream &operator<<(std::ostream &os, const Expr &expr) {
    expr.print(os);
    return os;
  }
};

/// @brief AST leaf node holding a floating-point literal.
struct NumberExpr : Expr {
  double value{}; ///< Numeric value of the literal.

  /// @brief Constructs a numeric literal node and logs its creation.
  explicit NumberExpr(double v) : value(v) {
    trace::log_call();
    std::cout << "Expr: " << *this << '\n';
  }

  /// @copydoc Expr::accept
  void accept(ExprVisitor &visitor) const override {
    trace::log_call();
    visitor.visit(*this);
  }

  /// @copydoc Expr::print
  void print(std::ostream &os) const override {
    os << "NumberExpr(" << value << ')';
  }
};

/// @brief AST node representing a unary operation (`+` or `-`).
struct UnaryExpr : Expr {
  char op{};                     ///< Unary operator character (`'+'` or `'-'`).
  std::unique_ptr<Expr> operand; ///< Operand sub-expression.

  /// @brief Constructs a unary expression node and logs its creation.
  UnaryExpr(char operation, std::unique_ptr<Expr> expr)
      : op(operation), operand(std::move(expr)) {
    trace::log_call();
    std::cout << "Expr: " << *this << '\n';
  }

  /// @copydoc Expr::accept
  void accept(ExprVisitor &visitor) const override {
    trace::log_call();
    visitor.visit(*this);
  }

  /// @copydoc Expr::print
  void print(std::ostream &os) const override {
    os << "UnaryExpr(" << op;
    if (operand) {
      os << *operand;
    }
    os << ')';
  }
};

/// @brief AST node representing a binary operation (`+`, `-`, `*`, `/`, `^`).
struct BinaryExpr : Expr {
  char op{};                   ///< Binary operator character.
  std::unique_ptr<Expr> left;  ///< Left-hand side sub-expression.
  std::unique_ptr<Expr> right; ///< Right-hand side sub-expression.

  /// @brief Constructs a binary expression node and logs its creation.
  BinaryExpr(char operation, std::unique_ptr<Expr> lhs,
             std::unique_ptr<Expr> rhs)
      : op(operation), left(std::move(lhs)), right(std::move(rhs)) {
    trace::log_call();
    std::cout << "Expr: " << *this << '\n';
  }

  /// @copydoc Expr::accept
  void accept(ExprVisitor &visitor) const override {
    trace::log_call();
    visitor.visit(*this);
  }

  /// @copydoc Expr::print
  void print(std::ostream &os) const override {
    os << "BinaryExpr(";
    if (left) {
      os << *left;
    }
    os << ' ' << op << ' ';
    if (right) {
      os << *right;
    }
    os << ')';
  }
};

/// @brief Concrete Visitor that evaluates an expression AST to a `double`.
class EvalVisitor : public ExprVisitor {
public:
  /// @brief Evaluates the given AST root and returns the computed result.
  /// @param root Root node of the expression AST.
  /// @return Computed numeric result.
  /// @throws std::invalid_argument On division by zero or unknown operator.
  double evaluate(const Expr &root) {
    trace::log_call();
    root.accept(*this);
    return result_;
  }

  /// @copydoc ExprVisitor::visit(const NumberExpr&)
  void visit(const NumberExpr &expr) override {
    trace::log_call();
    result_ = expr.value;
  }

  /// @copydoc ExprVisitor::visit(const UnaryExpr&)
  void visit(const UnaryExpr &expr) override {
    trace::log_call();
    expr.operand->accept(*this);
    if (expr.op == '-') {
      result_ = -result_;
    } else if (expr.op != '+') {
      throw std::invalid_argument(std::string("Unknown unary operator: ") +
                                  expr.op);
    }
  }

  /// @copydoc ExprVisitor::visit(const BinaryExpr&)
  void visit(const BinaryExpr &expr) override {
    trace::log_call();
    expr.left->accept(*this);
    const double lhs = result_;
    expr.right->accept(*this);
    const double rhs = result_;

    switch (expr.op) {
    case '+':
      result_ = lhs + rhs;
      break;
    case '-':
      result_ = lhs - rhs;
      break;
    case '*':
      result_ = lhs * rhs;
      break;
    case '/':
      if (rhs == 0.0) {
        throw std::invalid_argument("Division by zero");
      }
      result_ = lhs / rhs;
      break;
    case '^':
      result_ = std::pow(lhs, rhs);
      break;
    default:
      throw std::invalid_argument(std::string("Unknown binary operator: ") +
                                  expr.op);
    }
  }

private:
  double result_{0.0};
};

/// @brief Concrete Visitor that renders an expression AST as an ASCII tree
/// diagram.
class AstPrintVisitor : public ExprVisitor {
public:
  /// @brief Formats the AST rooted at `root` into a multi-line ASCII tree
  /// string.
  /// @param root Root node of the expression AST.
  /// @return Multi-line tree visualization.
  std::string render(const Expr &root) {
    trace::log_call();
    out_.str("");
    out_.clear();
    prefix_.clear();
    is_root_ = true;
    is_last_ = true;
    root.accept(*this);
    return out_.str();
  }

  /// @copydoc ExprVisitor::visit(const NumberExpr&)
  void visit(const NumberExpr &expr) override {
    trace::log_call();
    write_branch();
    out_ << std::setprecision(12) << expr.value << '\n';
  }

  /// @copydoc ExprVisitor::visit(const UnaryExpr&)
  void visit(const UnaryExpr &expr) override {
    trace::log_call();
    write_branch();
    out_ << "(unary " << expr.op << ")\n";

    const std::string saved_prefix = prefix_;
    if (!is_root_) {
      prefix_ += is_last_ ? "    " : "|   ";
    }
    is_root_ = false;
    is_last_ = true;
    expr.operand->accept(*this);
    prefix_ = saved_prefix;
  }

  /// @copydoc ExprVisitor::visit(const BinaryExpr&)
  void visit(const BinaryExpr &expr) override {
    trace::log_call();
    write_branch();
    out_ << '(' << expr.op << ")\n";

    const std::string saved_prefix = prefix_;
    if (!is_root_) {
      prefix_ += is_last_ ? "    " : "|   ";
    }

    is_root_ = false;
    is_last_ = false;
    expr.left->accept(*this);

    is_root_ = false;
    is_last_ = true;
    expr.right->accept(*this);

    prefix_ = saved_prefix;
  }

private:
  void write_branch() {
    if (!is_root_) {
      out_ << prefix_ << (is_last_ ? "`-- " : "|-- ");
    }
  }

  std::ostringstream out_;
  std::string prefix_;
  bool is_root_{true};
  bool is_last_{true};
};

} // namespace calc

namespace calc::detail {

enum class TokenKind {
  Number,
  Plus,
  Minus,
  Star,
  Slash,
  Caret,
  LParen,
  RParen,
  End,
};

struct Token {
  TokenKind kind{TokenKind::End};
  double number{0.0};
  std::size_t pos{0};

  /// @brief Streams a human-readable representation of the token.
  friend std::ostream &operator<<(std::ostream &os, const Token &tok) {
    os << "Token(";
    switch (tok.kind) {
    case TokenKind::Number:
      os << "Number=" << tok.number;
      break;
    case TokenKind::Plus:
      os << "'+'";
      break;
    case TokenKind::Minus:
      os << "'-'";
      break;
    case TokenKind::Star:
      os << "'*'";
      break;
    case TokenKind::Slash:
      os << "'/'";
      break;
    case TokenKind::Caret:
      os << "'^'";
      break;
    case TokenKind::LParen:
      os << "'('";
      break;
    case TokenKind::RParen:
      os << "')'";
      break;
    case TokenKind::End:
      os << "End";
      break;
    }
    return os << ", pos=" << tok.pos << ')';
  }
};

inline std::vector<Token> tokenize(std::string_view input) {
  trace::log_call();
  std::vector<Token> tokens;
  auto emit = [&](Token tok) {
    std::cout << tok << '\n';
    tokens.push_back(tok);
  };

  std::size_t i = 0;

  while (i < input.size()) {
    if (std::isspace(static_cast<unsigned char>(input[i]))) {
      ++i;
      continue;
    }

    const char ch = input[i];
    if (std::isdigit(static_cast<unsigned char>(ch)) || ch == '.') {
      const std::string tail(input.substr(i));
      char *end_ptr = nullptr;
      const double val = std::strtod(tail.c_str(), &end_ptr);
      const auto consumed = static_cast<std::size_t>(end_ptr - tail.c_str());
      if (consumed == 0) {
        throw std::invalid_argument("Invalid number at position " +
                                    std::to_string(i));
      }
      emit({TokenKind::Number, val, i});
      i += consumed;
      continue;
    }

    switch (ch) {
    case '+':
      emit({TokenKind::Plus, 0.0, i});
      break;
    case '-':
      emit({TokenKind::Minus, 0.0, i});
      break;
    case '*':
      emit({TokenKind::Star, 0.0, i});
      break;
    case '/':
      emit({TokenKind::Slash, 0.0, i});
      break;
    case '^':
      emit({TokenKind::Caret, 0.0, i});
      break;
    case '(':
      emit({TokenKind::LParen, 0.0, i});
      break;
    case ')':
      emit({TokenKind::RParen, 0.0, i});
      break;
    default:
      throw std::invalid_argument(std::string("Unexpected character '") + ch +
                                  "' at position " + std::to_string(i));
    }
    ++i;
  }

  emit({TokenKind::End, 0.0, i});
  return tokens;
}

class Parser {
public:
  explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

  std::unique_ptr<Expr> parse() {
    trace::log_call();
    if (peek().kind == TokenKind::End) {
      throw std::invalid_argument("Empty expression");
    }
    auto expr = parse_additive();
    if (peek().kind != TokenKind::End) {
      throw std::invalid_argument("Unexpected token at position " +
                                  std::to_string(peek().pos));
    }
    return expr;
  }

private:
  const Token &peek() const noexcept {
    trace::log_call();
    return tokens_[pos_];
  }

  const Token &advance() {
    trace::log_call();
    const std::size_t idx = pos_;
    const Token &tok = tokens_[pos_++];
    std::cout << "Parser[pos=" << idx << "]: " << tok << '\n';
    return tok;
  }

  // additive := multiplicative (('+' | '-') multiplicative)*
  std::unique_ptr<Expr> parse_additive() {
    trace::log_call();
    auto node = parse_multiplicative();
    while (peek().kind == TokenKind::Plus || peek().kind == TokenKind::Minus) {
      const char op = advance().kind == TokenKind::Plus ? '+' : '-';
      auto rhs = parse_multiplicative();
      node = std::make_unique<BinaryExpr>(op, std::move(node), std::move(rhs));
    }
    return node;
  }

  // multiplicative := power (('*' | '/') power)*
  std::unique_ptr<Expr> parse_multiplicative() {
    trace::log_call();
    auto node = parse_power();
    while (peek().kind == TokenKind::Star || peek().kind == TokenKind::Slash) {
      const char op = advance().kind == TokenKind::Star ? '*' : '/';
      auto rhs = parse_power();
      node = std::make_unique<BinaryExpr>(op, std::move(node), std::move(rhs));
    }
    return node;
  }

  // power := unary ('^' power)?   (right-associative)
  std::unique_ptr<Expr> parse_power() {
    trace::log_call();
    auto node = parse_unary();
    if (peek().kind == TokenKind::Caret) {
      advance();
      auto rhs = parse_power();
      node = std::make_unique<BinaryExpr>('^', std::move(node), std::move(rhs));
    }
    return node;
  }

  // unary := ('+' | '-') unary | primary
  std::unique_ptr<Expr> parse_unary() {
    trace::log_call();
    if (peek().kind == TokenKind::Plus || peek().kind == TokenKind::Minus) {
      const char op = advance().kind == TokenKind::Plus ? '+' : '-';
      return std::make_unique<UnaryExpr>(op, parse_unary());
    }
    return parse_primary();
  }

  // primary := NUMBER | '(' additive ')'
  std::unique_ptr<Expr> parse_primary() {
    trace::log_call();
    const Token tok = peek();
    if (tok.kind == TokenKind::Number) {
      advance();
      return std::make_unique<NumberExpr>(tok.number);
    }
    if (tok.kind == TokenKind::LParen) {
      advance();
      auto inner = parse_additive();
      if (peek().kind != TokenKind::RParen) {
        throw std::invalid_argument("Missing closing ')' for '(' at position " +
                                    std::to_string(tok.pos));
      }
      advance();
      return inner;
    }
    throw std::invalid_argument("Expected number or '(' at position " +
                                std::to_string(tok.pos));
  }

  std::vector<Token> tokens_;
  std::size_t pos_{0};
};

} // namespace calc::detail

export namespace calc {

/// @brief Parses an arithmetic expression string into an AST.
/// @details Supports `+`, `-`, `*`, `/`, `^` (right-associative power), unary
/// `+`/`-`,
///          parentheses, and floating-point literals.
/// @param input Arithmetic expression string (e.g., `"2+5 * ( 3 - 4/6 )"`).
/// @return Root node of the parsed expression AST.
/// @throws std::invalid_argument On syntax errors or empty input.
inline std::unique_ptr<Expr> parse_expression(std::string_view input) {
  trace::log_call();
  detail::Parser parser(detail::tokenize(input));
  return parser.parse();
}

/// @brief Convenience helper that parses and evaluates an expression using
/// `EvalVisitor`.
/// @param input Arithmetic expression string.
/// @return Computed numeric result.
/// @throws std::invalid_argument On syntax errors or division by zero.
inline double evaluate(std::string_view input) {
  trace::log_call();
  const auto ast = parse_expression(input);
  EvalVisitor evaluator;
  return evaluator.evaluate(*ast);
}

/// @brief Convenience helper that parses an expression and renders its AST via
/// `AstPrintVisitor`.
/// @param input Arithmetic expression string.
/// @return Multi-line ASCII tree visualization of the AST.
/// @throws std::invalid_argument On syntax errors.
inline std::string visualize_ast(std::string_view input) {
  trace::log_call();
  const auto ast = parse_expression(input);
  AstPrintVisitor printer;
  return printer.render(*ast);
}

} // namespace calc
