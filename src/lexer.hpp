#ifndef JFTT_LEXER_HPP
#define JFTT_LEXER_HPP

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

namespace jftt {

enum class TokenKind {
    EndOfInput, Invalid, Identifier, Number,
    Procedure, Program, Is, Begin, End, Read, Write,
    If, Then, Else, EndIf, While, Do, EndWhile, Repeat, Until,
    For, From, To, DownTo, EndFor, InputParameter, OutputParameter, ArrayParameter,
    Assign, Plus, Minus, Multiply, Divide, Modulo,
    Equal, NotEqual, Greater, Less, GreaterEqual, LessEqual,
    LeftParen, RightParen, LeftBracket, RightBracket, Comma, Colon, Semicolon
};

struct SourceLocation {
    std::size_t line = 1;
    std::size_t column = 1;
};

struct Token {
    TokenKind kind;
    std::string text;
    SourceLocation location;
};

struct LexerState;

class Lexer {
public:
    explicit Lexer(std::string_view source);
    ~Lexer();

    Token next();

private:
    std::unique_ptr<LexerState> state_;
};

} // namespace jftt

#endif
