#include <iostream>
#include <string>
#include <deque>
#include "calculator.hpp"

int main() {
    std::cout << "Simple Calculator (type 'exit' to quit, 'history' for history)\n";

    std::unordered_map<std::string, double> variables;
    std::deque<std::string> history;
    const size_t MAX_HISTORY = 100;
    std::string line;

    while (std::getline(std::cin, line)) {
        if (line == "exit") break;
        if (line == "history") {
            for (size_t i = 0; i < history.size(); ++i)
                std::cout << i + 1 << ": " << history[i] << "\n";
            continue;
        }

        auto result = calc::evaluate(line, variables);
        if (result) {
            std::visit([&](auto&& r) {
                using T = std::decay_t<decltype(r)>;
                if constexpr (std::is_same_v<T, calc::AssignResult>) {
                    std::cout << r.var_name << " = " << r.value << "\n";
                    if (history.size() >= MAX_HISTORY) history.pop_front();
                    history.push_back(line);
                } else {
                    std::cout << "= " << r.value << "\n";
                    if (history.size() >= MAX_HISTORY) history.pop_front();
                    history.push_back(line + " = " + std::format("{:g}", r.value));
                }
            }, *result);
        } else {
            std::cout << "Error: " << result.error() << "\n";
        }
    }
}

