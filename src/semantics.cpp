#include "semantics.hpp"

#include <charconv>
#include <unordered_map>
#include <utility>

namespace jftt {
namespace {

struct Variable {
    std::size_t address;
    bool initialized = false;
};

using Variables = std::unordered_map<std::string, Variable>;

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

Variables declare_variables(const std::vector<Token>& declarations) {
    Variables variables;
    for (const auto& declaration : declarations) {
        if (!variables.emplace(declaration.text, Variable{variables.size() + 1}).second) {
            throw SemanticError(declaration.location,
                                "Duplicate declaration of '" + declaration.text + "'");
        }
    }
    return variables;
}

Variable& find_variable(Variables& variables, const Token& name) {
    const auto found = variables.find(name.text);
    if (found == variables.end()) {
        throw SemanticError(name.location, "Undeclared variable '" + name.text + "'");
    }
    return found->second;
}

ResolvedOperand resolve_value(const Token& operand, Variables& variables) {
    if (operand.kind == TokenKind::Number) {
        return parse_literal(operand);
    }
    const auto& variable = find_variable(variables, operand);
    if (!variable.initialized) {
        throw SemanticError(operand.location, "Uninitialized variable '" + operand.text + "'");
    }
    return variable.address;
}

ResolvedIoCommand resolve_io(const IoCommand& command, Variables& variables) {
    if (command.kind == CommandKind::Write) {
        return {command.kind, resolve_value(command.operand, variables)};
    }
    auto& variable = find_variable(variables, command.operand);
    variable.initialized = true;
    return {command.kind, variable.address};
}

ResolvedAssignment resolve_assignment(const Assignment& command, Variables& variables) {
    auto& destination = find_variable(variables, command.destination);
    const auto& source = command.expression;
    ResolvedExpression expression{resolve_value(source.left, variables), std::nullopt};
    if (source.tail) {
        expression.tail = ResolvedTail{
            source.tail->operation, resolve_value(source.tail->right, variables)
        };
    }
    destination.initialized = true;
    return {destination.address, expression};
}

std::vector<ResolvedCommand> resolve_block(const std::vector<Command>& block,
                                           Variables& variables);

ResolvedCondition resolve_condition(const Condition& condition, Variables& variables) {
    return {resolve_value(condition.left, variables), condition.comparison,
            resolve_value(condition.right, variables)};
}

std::unique_ptr<ResolvedIf> resolve_if(const IfCommand& command, Variables& variables) {
    auto result = std::make_unique<ResolvedIf>(ResolvedIf{
        resolve_condition(command.condition, variables), {}, {}
    });

    auto then_variables = variables;
    result->then_branch = resolve_block(command.then_branch, then_variables);
    result->else_branch = resolve_block(command.else_branch, variables);
    for (auto& [name, variable] : variables) {
        variable.initialized = variable.initialized && then_variables.at(name).initialized;
    }
    return result;
}

std::unique_ptr<ResolvedLoop> resolve_loop(const LoopCommand& command, Variables& variables) {
    if (command.kind == LoopKind::While) {
        auto condition = resolve_condition(command.condition, variables);
        // Pętla WHILE może się nie wykonać, więc sprawdzamy ciało na kopii stanu.
        auto body_variables = variables;
        auto body = resolve_block(command.body, body_variables);
        return std::make_unique<ResolvedLoop>(ResolvedLoop{
            command.kind, condition, std::move(body)
        });
    }

    // Ciało REPEAT wykona się przed sprawdzeniem warunku.
    auto body = resolve_block(command.body, variables);
    auto condition = resolve_condition(command.condition, variables);
    return std::make_unique<ResolvedLoop>(ResolvedLoop{
        command.kind, condition, std::move(body)
    });
}

std::vector<ResolvedCommand> resolve_block(const std::vector<Command>& block,
                                           Variables& variables) {
    std::vector<ResolvedCommand> commands;
    commands.reserve(block.size());
    for (const auto& command : block) {
        if (const auto* io = std::get_if<IoCommand>(&command)) {
            commands.push_back(resolve_io(*io, variables));
        } else if (const auto* assignment = std::get_if<Assignment>(&command)) {
            commands.push_back(resolve_assignment(*assignment, variables));
        } else if (const auto* branch = std::get_if<std::unique_ptr<IfCommand>>(&command)) {
            commands.push_back(resolve_if(**branch, variables));
        } else {
            commands.push_back(resolve_loop(*std::get<std::unique_ptr<LoopCommand>>(command),
                                            variables));
        }
    }
    return commands;
}

} // namespace

std::vector<ResolvedCommand> analyze(const Program& program) {
    auto variables = declare_variables(program.declarations);
    return resolve_block(program.commands, variables);
}

} // namespace jftt
