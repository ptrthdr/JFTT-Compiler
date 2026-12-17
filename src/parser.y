%{
#include "parser.hpp"

#include <utility>

struct ParserState {
    jftt::Lexer& lexer;
    jftt::Program program;
    std::vector<jftt::Token> tokens;
    std::vector<jftt::Expression> expressions;
    std::string error;
};
%}

%pure-parser
%error-verbose
%parse-param { ParserState& state }
%lex-param { ParserState& state }

%union {
    std::size_t index;
}

%token PROGRAM "PROGRAM" IS "IS" BEGIN_BLOCK "BEGIN" END_BLOCK "END"
%token <index> READ "READ" WRITE "WRITE" IDENTIFIER "identifier" NUMBER "number" MINUS "-"
%token COMMA "," SEMICOLON ";" ASSIGN ":=" PLUS "+"
%token INVALID "invalid token" UNSUPPORTED "unsupported token"
%type <index> value expression

%{
static int yylex(YYSTYPE* value, ParserState& state);
static void yyerror(ParserState& state, const char* message);
%}

%%

program:
    PROGRAM IS optional_declarations BEGIN_BLOCK commands END_BLOCK
;

optional_declarations:
    /* Brak deklaracji. */
  | declarations
;

declarations:
    IDENTIFIER { state.program.declarations.push_back(state.tokens[$1]); }
  | declarations COMMA IDENTIFIER
      { state.program.declarations.push_back(state.tokens[$3]); }
;

commands:
    command
  | commands command
;

command:
    READ IDENTIFIER SEMICOLON {
        state.program.commands.push_back(jftt::IoCommand{
            jftt::CommandKind::Read, state.tokens[$1].location, state.tokens[$2]
        });
    }
  | WRITE value SEMICOLON {
        state.program.commands.push_back(jftt::IoCommand{
            jftt::CommandKind::Write, state.tokens[$1].location, state.tokens[$2]
        });
    }
  | IDENTIFIER ASSIGN expression SEMICOLON {
        state.program.commands.push_back(jftt::Assignment{
            state.tokens[$1], std::move(state.expressions[$3])
        });
    }
;

expression:
    value {
        $$ = state.expressions.size();
        state.expressions.push_back({state.tokens[$1], std::nullopt});
    }
  | value PLUS value {
        $$ = state.expressions.size();
        state.expressions.push_back({
            state.tokens[$1], jftt::BinaryTail{jftt::Operator::Add, state.tokens[$3]}
        });
    }
  | value MINUS value {
        $$ = state.expressions.size();
        state.expressions.push_back({
            state.tokens[$1], jftt::BinaryTail{jftt::Operator::Subtract, state.tokens[$3]}
        });
    }
;

value:
    IDENTIFIER { $$ = $1; }
  | NUMBER     { $$ = $1; }
  | MINUS NUMBER {
        state.tokens[$2].text.insert(0, 1, '-');
        state.tokens[$2].location = state.tokens[$1].location;
        $$ = $2;
    }
;

%%

static int yylex(YYSTYPE* value, ParserState& state) {
    value->index = state.tokens.size();
    const auto& token = state.tokens.emplace_back(state.lexer.next());
    using Kind = jftt::TokenKind;
    switch (token.kind) {
    case Kind::EndOfInput: return 0;
    case Kind::Invalid: return INVALID;
    case Kind::Program: return PROGRAM;
    case Kind::Is: return IS;
    case Kind::Begin: return BEGIN_BLOCK;
    case Kind::End: return END_BLOCK;
    case Kind::Read: return READ;
    case Kind::Write: return WRITE;
    case Kind::Identifier: return IDENTIFIER;
    case Kind::Number: return NUMBER;
    case Kind::Assign: return ASSIGN;
    case Kind::Plus: return PLUS;
    case Kind::Minus: return MINUS;
    case Kind::Comma: return COMMA;
    case Kind::Semicolon: return SEMICOLON;
    default: return UNSUPPORTED;
    }
}

static void yyerror(ParserState& state, const char* message) {
    state.error = message;
}

jftt::Program jftt::parse(Lexer& lexer) {
    ParserState state{lexer, {}, {}, {}, {}};
    const int status = yyparse(state);
    if (status == 0) {
        return std::move(state.program);
    }
    if (status == 2) {
        throw std::runtime_error("Parser ran out of memory");
    }

    const auto& token = state.tokens.back();
    if (token.kind == TokenKind::Invalid) {
        throw ParseError(token.location, "Invalid token '" + token.text + "'");
    }
    std::string message = state.error;
    if (!token.text.empty()) {
        message += " near '" + token.text + "'";
    }
    throw ParseError(token.location, message);
}
