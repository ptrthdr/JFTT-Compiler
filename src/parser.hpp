#ifndef JFTT_PARSER_HPP
#define JFTT_PARSER_HPP

#include "lexer.hpp"

#include <memory>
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

enum class Comparison { Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual };

struct Condition {
    Token left;
    Comparison comparison;
    Token right;
};

struct IfCommand;
struct LoopCommand;
struct ForCommand;
using Command = std::variant<IoCommand, Assignment, std::unique_ptr<IfCommand>,
                             std::unique_ptr<LoopCommand>, std::unique_ptr<ForCommand>>;

struct IfCommand {
    Condition condition;
    std::vector<Command> then_branch;
    std::vector<Command> else_branch;
};

enum class LoopKind { While, Repeat };

struct LoopCommand {
    LoopKind kind;
    Condition condition;
    std::vector<Command> body;
};

enum class Direction { Up, Down };

struct ForCommand {
    Token iterator;
    Token first;
    Token last;
    Direction direction;
    std::vector<Command> body;
};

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
