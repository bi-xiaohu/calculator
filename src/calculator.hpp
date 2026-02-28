#pragma once
#include <string_view>
#include <string>
#include <vector>
#include <variant>
#include <optional>
#include <expected>  // C++23
#include <system_error>
#include <format>
#include <charconv>
#include <unordered_map>
#include <deque>

namespace calc {

// ── Token 类型 ────────────────────────────────────────────────
struct Number { double value; };
struct Plus {};
struct Minus {};
struct Mul {};
struct Div {};
struct LParen {};
struct RParen {};
struct Variable { std::string name; };
struct Assignment {};

using Token = std::variant<Number, Plus, Minus, Mul, Div, LParen, RParen, Variable, Assignment>;

struct AssignResult { std::string var_name; double value; };
struct ExprResult   { double value; };
using EvalResult = std::variant<AssignResult, ExprResult>;

// ── 你需要实现的接口 ──────────────────────────────────────────

// 1. 词法分析：把字符串拆成 Token 序列
//    "3 + 4 * 2" → [Number{3}, Plus{}, Number{4}, Mul{}, Number{2}]
//    遇到非法字符返回 unexpected(错误信息)
std::expected<std::vector<Token>, std::string>
tokenize(std::string_view input);

// 2. 语法分析 + 求值：把 Token 序列计算出结果
//    需要处理运算符优先级（* / 高于 + -）和括号
std::expected<EvalResult, std::string>
evaluate(std::vector<Token> tokens, std::unordered_map<std::string, double>& variables);

// 3. 对外统一入口
inline std::expected<EvalResult, std::string>
evaluate(std::string_view input, std::unordered_map<std::string, double>& variables) {
    return tokenize(input).and_then(
        [&variables](auto tokens) { return evaluate(std::move(tokens), variables); }
    );
}

} // namespace calc
