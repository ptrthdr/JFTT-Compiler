#ifndef JFTT_SEMANTICS_HPP
#define JFTT_SEMANTICS_HPP

#include "parser.hpp"

#include <cstdint>
#include <variant>

namespace jftt {

class SemanticError : public std::runtime_error {
public:
    SemanticError(SourceLocation location, const std::string& message)
        : std::runtime_error(message), location(location) {}

    SourceLocation location;
};

using ResolvedOperand = std::variant<std::size_t, std::int64_t>;

struct ResolvedIoCommand {
    CommandKind kind;
    ResolvedOperand operand;
};

struct ResolvedTail {
    Operator operation;
    ResolvedOperand right;
};

struct ResolvedExpression {
    ResolvedOperand left;
    std::optional<ResolvedTail> tail;
};

struct ResolvedAssignment {
    std::size_t destination;
    ResolvedExpression expression;
};

struct ResolvedCondition {
    ResolvedOperand left;
    Comparison comparison;
    ResolvedOperand right;
};

struct ResolvedIf;
struct ResolvedLoop;
struct ResolvedFor;
using ResolvedCommand = std::variant<ResolvedIoCommand, ResolvedAssignment,
                                     std::unique_ptr<ResolvedIf>, std::unique_ptr<ResolvedLoop>,
                                     std::unique_ptr<ResolvedFor>>;

struct ResolvedIf {
    ResolvedCondition condition;
    std::vector<ResolvedCommand> then_branch;
    std::vector<ResolvedCommand> else_branch;
};

struct ResolvedLoop {
    LoopKind kind;
    ResolvedCondition condition;
    std::vector<ResolvedCommand> body;
};

struct ResolvedFor {
    std::size_t iterator;
    std::size_t bound;
    ResolvedOperand first;
    ResolvedOperand last;
    Direction direction;
    std::vector<ResolvedCommand> body;
};

std::vector<ResolvedCommand> analyze(const Program& program);

} // namespace jftt

#endif
