#include "semantics.hpp"

#include <charconv>
#include <unordered_map>

namespace jftt {
namespace {

struct Variable {
    std::size_t address;
    bool initialized = false;
};

std::int64_t parse_literal(const Token& token) {
    std::int64_t value = 0;
    const auto* end = token.text.data() + token.text.size();
    const auto result = std::from_chars(token.text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) {
        throw SemanticError(token.location,
                            "Integer literal is outside the signed 64-bit range");
    }
    return value;
}

} // namespace

std::vector<ResolvedIoCommand> analyze(const Program& program) {
    std::unordered_map<std::string, Variable> variables;
    for (const auto& declaration : program.declarations) {
        if (!variables.emplace(declaration.text, Variable{variables.size() + 1}).second) {
            throw SemanticError(declaration.location,
                                "Duplicate declaration of '" + declaration.text + "'");
        }
    }

    std::vector<ResolvedIoCommand> commands;
    commands.reserve(program.commands.size());
    for (const auto& command : program.commands) {
        const auto& operand = command.operand;
        if (command.kind == CommandKind::Write && operand.kind == TokenKind::Number) {
            commands.push_back({command.kind, parse_literal(operand)});
            continue;
        }

        const auto found = variables.find(operand.text);
        if (found == variables.end()) {
            throw SemanticError(operand.location,
                                "Undeclared variable '" + operand.text + "'");
        }
        auto& variable = found->second;
        if (command.kind == CommandKind::Read) {
            variable.initialized = true;
        } else if (!variable.initialized) {
            throw SemanticError(operand.location,
                                "Uninitialized variable '" + operand.text + "'");
        }
        commands.push_back({command.kind, variable.address});
    }
    return commands;
}

} // namespace jftt
