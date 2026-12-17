#ifndef JFTT_PARSER_HPP
#define JFTT_PARSER_HPP

#include "lexer.hpp"

#include <optional>
#include <stdexcept>
#include <variant>
#include <vector>

namespace jftt {

enum class CommandKind { Read, Write };

struct IoCommand {
    CommandKind kind;
    SourceLocation location;
    Token operand;
};

enum class Operator { Add, Subtract };

struct BinaryTail {
    Operator operation;
    Token right;
};

struct Expression {
    Token left;
    std::optional<BinaryTail> tail;
};

struct Assignment {
    Token destination;
    Expression expression;
};

using Command = std::variant<IoCommand, Assignment>;

struct Program {
    std::vector<Token> declarations;
    std::vector<Command> commands;
};

class ParseError : public std::runtime_error {
public:
    ParseError(SourceLocation location, const std::string& message)
        : std::runtime_error(message), location(location) {}

    SourceLocation location;
};

Program parse(Lexer& lexer);

} // namespace jftt

#endif
