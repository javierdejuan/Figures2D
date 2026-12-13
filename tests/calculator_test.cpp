#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

import calculator;

namespace {

constexpr double kEps = 1e-9;

TEST(CalculatorEvalTest, PromptExpression) {
    // 2 + 5 * (3 - 4/6) = 2 + 5 * (7/3) = 41/3
    EXPECT_NEAR(calc::evaluate("2+5 * ( 3 - 4/6 )"), 41.0 / 3.0, kEps);
}

TEST(CalculatorEvalTest, OperatorPrecedenceAndAssociativity) {
    EXPECT_DOUBLE_EQ(calc::evaluate("2 + 3 * 4"), 14.0);
    EXPECT_DOUBLE_EQ(calc::evaluate("(2 + 3) * 4"), 20.0);
    EXPECT_DOUBLE_EQ(calc::evaluate("10 - 3 - 2"), 5.0);
    EXPECT_DOUBLE_EQ(calc::evaluate("24 / 6 / 2"), 2.0);
    // Power is right-associative: 2 ^ (3 ^ 2) = 2 ^ 9 = 512
    EXPECT_DOUBLE_EQ(calc::evaluate("2 ^ 3 ^ 2"), 512.0);
}

TEST(CalculatorEvalTest, UnaryOperatorsAndDecimals) {
    EXPECT_DOUBLE_EQ(calc::evaluate("-5 + 12.5"), 7.5);
    EXPECT_DOUBLE_EQ(calc::evaluate("-(2 + 3) * +2"), -10.0);
    EXPECT_DOUBLE_EQ(calc::evaluate("--4"), 4.0);
}

TEST(CalculatorAstTest, VisualizesPromptExpressionTree) {
    const std::string expected =
        "(+)\n"
        "|-- 2\n"
        "`-- (*)\n"
        "    |-- 5\n"
        "    `-- (-)\n"
        "        |-- 3\n"
        "        `-- (/)\n"
        "            |-- 4\n"
        "            `-- 6\n";

    EXPECT_EQ(calc::visualize_ast("2+5 * ( 3 - 4/6 )"), expected);
}

TEST(CalculatorAstTest, VisualizesUnaryNode) {
    const std::string expected =
        "(unary -)\n"
        "`-- (+)\n"
        "    |-- 1\n"
        "    `-- 2\n";

    EXPECT_EQ(calc::visualize_ast("-(1 + 2)"), expected);
}

TEST(CalculatorErrorTest, DivisionByZeroThrows) {
    EXPECT_THROW([[maybe_unused]] const double r = calc::evaluate("10 / (3 - 3)"), std::invalid_argument);
}

TEST(CalculatorErrorTest, SyntaxErrorsThrow) {
    EXPECT_THROW([[maybe_unused]] auto ast = calc::parse_expression(""), std::invalid_argument);
    EXPECT_THROW([[maybe_unused]] auto ast = calc::parse_expression("(2 + 3"), std::invalid_argument);
    EXPECT_THROW([[maybe_unused]] auto ast = calc::parse_expression("2 + * 3"), std::invalid_argument);
    EXPECT_THROW([[maybe_unused]] auto ast = calc::parse_expression("2 @ 3"), std::invalid_argument);
    EXPECT_THROW([[maybe_unused]] auto ast = calc::parse_expression("2 + 3 )"), std::invalid_argument);
}

} // namespace
