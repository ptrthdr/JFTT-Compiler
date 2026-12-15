#ifndef JFTT_PARSER_HPP
#define JFTT_PARSER_HPP

#include "lexer.hpp"

#include <stdexcept>
#include <vector>

namespace jftt {

enum class CommandKind { Read, Write };

struct IoCommand {
    CommandKind kind;
    SourceLocation location;
    Token operand;
};

struct Program {
    std::vector<Token> declarations;
    std::vector<IoCommand> commands;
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
