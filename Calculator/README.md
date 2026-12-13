# Calculator — C++23 Visitor Pattern Expression Calculator

**Calculator** is a **C++23** command-line and interactive (REPL) arithmetic expression evaluator and **Abstract Syntax Tree (AST)** visualizer. It demonstrates the **Gang of Four Visitor pattern** using C++20/23 modules (`import` / `export`) and reuses the shared `libs::trace` library.

---

## Visitor Pattern Architecture

The library (`libs/calculator/calculator.cppm`) separates the **AST node hierarchy** from the **operations** performed over it:

| Role | Types | Responsibility |
| --- | --- | --- |
| **Element (AST)** | `calc::Expr`, `NumberExpr`, `UnaryExpr`, `BinaryExpr` | Immutable tree nodes exposing `accept(ExprVisitor&)` for double dispatch. |
| **Visitor Interface** | `calc::ExprVisitor` | Declares `visit()` overloads for `NumberExpr`, `UnaryExpr`, and `BinaryExpr`. |
| **Concrete Visitor 1** | `calc::EvalVisitor` | Evaluates the AST to a `double` (throws `std::invalid_argument` on division by zero). |
| **Concrete Visitor 2** | `calc::AstPrintVisitor` | Renders the AST as an indented ASCII tree diagram. |
| **Parser** | `calc::parse_expression()` | Lexer + recursive-descent parser building the AST with standard operator precedence. |

---

## Supported Operators & Precedence (highest to lowest)

1. Parentheses: `( ... )`
2. Unary operators: `+x`, `-x`
3. Power (right-associative): `^`
4. Multiplication & Division: `*`, `/`
5. Addition & Subtraction: `+`, `-`

---

## Building, Running & Testing

### Build & Run Tests
```powershell
cmake -B build
cmake --build build
.\build\tests\calculator_tests.exe
```

### Run from PowerShell
```powershell
# Evaluate a single expression and print its AST
.\build\Calculator\Calculator.exe "2+5 * ( 3 - 4/6 )"

# Enable colored runtime function-call tracing
.\build\Calculator\Calculator.exe -v "2+5 * ( 3 - 4/6 )"

# Interactive REPL mode
.\build\Calculator\Calculator.exe
```

### Example Output
```text
Expression: 2+5 * ( 3 - 4/6 )

AST:
(+)
|-- 2
`-- (*)
    |-- 5
    `-- (-)
        |-- 3
        `-- (/)
            |-- 4
            `-- 6

Result: 13.6666666667
```
