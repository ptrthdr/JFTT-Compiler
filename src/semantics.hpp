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

struct ResolvedIoCommand {
    CommandKind kind;
    std::variant<std::size_t, std::int64_t> operand;
};

std::vector<ResolvedIoCommand> analyze(const Program& program);

} // namespace jftt

#endif
