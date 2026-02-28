#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "../src/calculator.hpp"

using namespace Catch::Matchers;

// 辅助：求值并返回 double，失败时让测试失败
static double eval(std::string_view input,
                   std::unordered_map<std::string, double> vars = {}) {
    auto result = calc::evaluate(input, vars);
    REQUIRE(result.has_value());
    return std::get<calc::ExprResult>(*result).value;
}

static std::string eval_err(std::string_view input,
                            std::unordered_map<std::string, double> vars = {}) {
    auto result = calc::evaluate(input, vars);
    REQUIRE_FALSE(result.has_value());
    return result.error();
}

// ── tokenize ─────────────────────────────────────────────────────

TEST_CASE("tokenize: basic tokens", "[tokenize]") {
    auto result = calc::tokenize("1 + 2");
    REQUIRE(result.has_value());
    REQUIRE(result->size() == 3);
    CHECK(std::holds_alternative<calc::Number>((*result)[0]));
    CHECK(std::holds_alternative<calc::Plus>((*result)[1]));
    CHECK(std::holds_alternative<calc::Number>((*result)[2]));
}

TEST_CASE("tokenize: decimal number", "[tokenize]") {
    auto result = calc::tokenize("3.14");
    REQUIRE(result.has_value());
    REQUIRE(result->size() == 1);
    CHECK_THAT(std::get<calc::Number>((*result)[0]).value, WithinRel(3.14));
}

TEST_CASE("tokenize: invalid character", "[tokenize]") {
    auto result = calc::tokenize("1 @ 2");
    REQUIRE_FALSE(result.has_value());
}

TEST_CASE("tokenize: multiple decimal points", "[tokenize]") {
    auto result = calc::tokenize("3.1.4");
    REQUIRE_FALSE(result.has_value());
}

// ── evaluate: 基本运算 ────────────────────────────────────────────

TEST_CASE("evaluate: addition", "[evaluate]") {
    CHECK_THAT(eval("1 + 2"), WithinRel(3.0));
}

TEST_CASE("evaluate: subtraction", "[evaluate]") {
    CHECK_THAT(eval("5 - 3"), WithinRel(2.0));
}

TEST_CASE("evaluate: multiplication", "[evaluate]") {
    CHECK_THAT(eval("3 * 4"), WithinRel(12.0));
}

TEST_CASE("evaluate: division", "[evaluate]") {
    CHECK_THAT(eval("10 / 4"), WithinRel(2.5));
}

// ── 优先级与括号 ──────────────────────────────────────────────────

TEST_CASE("evaluate: operator precedence", "[evaluate]") {
    CHECK_THAT(eval("1 + 2 * 3"), WithinRel(7.0));
    CHECK_THAT(eval("2 * 3 + 4"), WithinRel(10.0));
}

TEST_CASE("evaluate: parentheses", "[evaluate]") {
    CHECK_THAT(eval("(1 + 2) * 3"), WithinRel(9.0));
    CHECK_THAT(eval("2 * (3 + 4)"), WithinRel(14.0));
}

TEST_CASE("evaluate: nested parentheses", "[evaluate]") {
    CHECK_THAT(eval("((2 + 3) * (4 - 1))"), WithinRel(15.0));
}

// ── 一元负号 ─────────────────────────────────────────────────────

TEST_CASE("evaluate: unary minus", "[evaluate]") {
    CHECK_THAT(eval("-3"), WithinRel(-3.0));
    CHECK_THAT(eval("-3 * 2"), WithinRel(-6.0));
    CHECK_THAT(eval("-(1 + 2)"), WithinRel(-3.0));
}

// ── 错误处理 ─────────────────────────────────────────────────────

TEST_CASE("evaluate: division by zero", "[evaluate]") {
    std::unordered_map<std::string, double> vars;
    auto result = calc::evaluate("1 / 0", vars);
    REQUIRE_FALSE(result.has_value());
    CHECK(result.error() == "Division by zero");
}

TEST_CASE("evaluate: unmatched parenthesis", "[evaluate]") {
    std::unordered_map<std::string, double> vars;
    CHECK_FALSE(calc::evaluate("(1 + 2", vars).has_value());
}

TEST_CASE("evaluate: empty input", "[evaluate]") {
    std::unordered_map<std::string, double> vars;
    CHECK_FALSE(calc::evaluate("", vars).has_value());
}

// ── 变量 ─────────────────────────────────────────────────────────

TEST_CASE("evaluate: variable assignment", "[variables]") {
    std::unordered_map<std::string, double> vars;
    auto result = calc::evaluate("x = 5", vars);
    REQUIRE(result.has_value());
    CHECK(std::holds_alternative<calc::AssignResult>(*result));
    CHECK_THAT(vars["x"], WithinRel(5.0));
}

TEST_CASE("evaluate: variable usage", "[variables]") {
    std::unordered_map<std::string, double> vars{{"x", 3.0}};
    CHECK_THAT(eval("x + 2", vars), WithinRel(5.0));
}

TEST_CASE("evaluate: undefined variable", "[variables]") {
    std::unordered_map<std::string, double> vars;
    CHECK_FALSE(calc::evaluate("undefined_var + 1", vars).has_value());
}

TEST_CASE("evaluate: ans is updated", "[variables]") {
    std::unordered_map<std::string, double> vars;
    calc::evaluate("3 + 4", vars);
    CHECK_THAT(vars["ans"], WithinRel(7.0));
    CHECK_THAT(eval("ans * 2", vars), WithinRel(14.0));
}
