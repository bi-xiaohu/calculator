#include "calculator.hpp"

namespace  {
    struct Parser {
        const std::vector<calc::Token>& tokens;
        std::unordered_map<std::string, double>& variables;
        size_t pos = 0;

        const calc::Token* peek() {
            if (pos >= tokens.size()) return nullptr;
            return &tokens[pos];
        }
        const calc::Token* consume() {
            if (pos >= tokens.size()) return nullptr;
            return &tokens[pos++];
        }

        std::expected<double, std::string> parse_expr() {
            auto result = parse_term();
            if (!result) return result;
            while (true) {
                auto peek = this->peek();
                if (peek && std::holds_alternative<calc::Plus>(*peek)) {
                    consume();
                    auto rhs = parse_term();
                    if (!rhs) return rhs;
                    result = *result + *rhs;
                } else if (peek && std::holds_alternative<calc::Minus>(*peek)) {
                    consume();
                    auto rhs = parse_term();
                    if (!rhs) return rhs;
                    result = *result - *rhs;
                } else {
                    break;
                }
            }
            return result;
        }
        std::expected<double, std::string> parse_term() {
            auto result = parse_factor();
            if (!result) return result;
            while (true) {
                auto peek = this->peek();
                if (peek && std::holds_alternative<calc::Mul>(*peek)) {
                    consume();
                    auto rhs = parse_factor();
                    if (!rhs) return rhs;
                    result = *result * *rhs;
                } else if (peek && std::holds_alternative<calc::Div>(*peek)) {
                    consume();
                    auto rhs = parse_factor();
                    if (!rhs) return rhs;
                    if (*rhs == 0) return std::unexpected("Division by zero");
                    result = *result / *rhs;
                } else {
                    break;
                }
            }
            return result;
        
        }
        std::expected<double, std::string> parse_factor() {
            if (pos >= tokens.size())
                return std::unexpected("Unexpected end of input");

            return std::visit([&](auto&& t) -> std::expected<double, std::string> {
                using T = std::decay_t<decltype(t)>;
                if constexpr (std::is_same_v<T, calc::Number>) {
                    ++pos;
                    return t.value;
                } else if constexpr (std::is_same_v<T, calc::LParen>) {
                    ++pos;
                    auto result = parse_expr();
                    if (!result) return result;
                    if (pos >= tokens.size() || !std::holds_alternative<calc::RParen>(tokens[pos]))
                        return std::unexpected("Expected ')'");
                    ++pos;
                    return result;
                } else if constexpr (std::is_same_v<T, calc::Minus>) {
                    ++pos;
                    auto result = parse_factor();
                    if (!result) return result;
                    return -*result;
                } else if constexpr (std::is_same_v<T, calc::Plus>) {
                    ++pos;
                    return parse_factor();
                } else if constexpr (std::is_same_v<T, calc::Variable>) {
                    auto it = variables.find(t.name);
                    if (it == variables.end()) {
                        return std::unexpected(std::format("Undefined variable: {}", t.name));
                    }
                    ++pos;
                    return it->second;
                } else {
                    return std::unexpected("Expected number or '('");
                }
            }, tokens[pos]);
        }
    };
}

namespace calc {

std::expected<std::vector<Token>, std::string>
tokenize(std::string_view input) {
    std::vector<Token> tokens;
    for (size_t i = 0; i < input.size(); ++i) {
        char c = input[i];
        if (isspace(c)) continue; // 跳过空白
        else if (isdigit(c)) {
            double value;
            int point_num = 0;
            size_t start = i;
            while (i + 1 < input.size() && (isdigit(input[i + 1]) || input[i + 1] == '.')) {
                if (input[i + 1] == '.' && ++point_num > 1) 
                    return std::unexpected(std::format("Invalid number: {}", input.substr(start, i - start + 1)));
                ++i;
            }
            auto [ptr, ec] = std::from_chars(input.data() + start, input.data() + i + 1, value);
            if (ec != std::errc()) 
                return std::unexpected("Invalid number: " + std::string(input.substr(start, i - start + 1)));

            tokens.push_back(Number{value});
        } else if (isalpha(c)) {
            size_t start = i;
            while (i + 1 < input.size() && (isalnum(input[i + 1]) || input[i + 1] == '_')) {
                ++i;
            }
            tokens.push_back(Variable{std::string(input.substr(start, i - start + 1))});
        } else if (c == '+') tokens.push_back(Plus{});
        else if (c == '-') tokens.push_back(Minus{});
        else if (c == '*') tokens.push_back(Mul{});
        else if (c == '/') tokens.push_back(Div{});
        else if (c == '(') tokens.push_back(LParen{});
        else if (c == ')') tokens.push_back(RParen{});
        else if (c == '=') tokens.push_back(Assignment{});
        else return std::unexpected(std::string("Invalid character: ") + c);
    }
    return tokens;
}

std::expected<EvalResult, std::string>
evaluate(std::vector<Token> tokens, std::unordered_map<std::string, double>& variables) {
    Parser parser{tokens, variables};
    // 只有 Variable 后面紧跟 Assignment 才是赋值语句
    bool is_assign = tokens.size() >= 2
        && std::holds_alternative<calc::Variable>(tokens[0])
        && std::holds_alternative<calc::Assignment>(tokens[1]);

    if (is_assign) {
        std::string var_name = std::get<calc::Variable>(*parser.consume()).name;
        parser.consume(); // consume '='
        auto result = parser.parse_expr();
        if (!result) return std::unexpected(result.error());
        if (parser.peek() != nullptr)
            return std::unexpected("Unexpected token after end of expression");
        variables[var_name] = *result;
        variables["ans"] = *result;
        return AssignResult{var_name, *result};
    } else {
        auto result = parser.parse_expr();
        if (!result) return std::unexpected(result.error());
        if (parser.peek() != nullptr)
            return std::unexpected("Unexpected token after end of expression");
        variables["ans"] = *result;
        return ExprResult{*result};
    }
}

} // namespace calc