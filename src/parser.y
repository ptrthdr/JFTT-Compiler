%{
#include "parser.hpp"

#include <utility>

struct ParserState {
    jftt::Lexer& lexer;
    jftt::Program program;
    std::vector<jftt::Token> tokens;
    std::vector<jftt::Expression> expressions;
    std::vector<jftt::Condition> conditions;
    std::vector<std::vector<jftt::Command>> blocks;
    std::string error;

    std::vector<jftt::Command> take_block() {
        auto block = std::move(blocks.back());
        blocks.pop_back();
        return block;
    }
};
%}

%pure-parser
%error-verbose
%parse-param { ParserState& state }
%lex-param { ParserState& state }

%union {
    std::size_t index;
    jftt::Comparison relation;
    jftt::Direction direction;
}

%token PROGRAM "PROGRAM" IS "IS" BEGIN_BLOCK "BEGIN" END_BLOCK "END"
%token <index> READ "READ" WRITE "WRITE" IDENTIFIER "identifier" NUMBER "number" MINUS "-"
%token COMMA "," SEMICOLON ";" ASSIGN ":=" PLUS "+"
%token IF "IF" THEN "THEN" ELSE "ELSE" END_IF "ENDIF"
%token WHILE "WHILE" DO "DO" END_WHILE "ENDWHILE" REPEAT "REPEAT" UNTIL "UNTIL"
%token FOR "FOR" FROM "FROM" TO "TO" DOWNTO "DOWNTO" END_FOR "ENDFOR"
%token EQUAL "=" NOT_EQUAL "!=" LESS "<" LESS_EQUAL "<=" GREATER ">" GREATER_EQUAL ">="
%token INVALID "invalid token" UNSUPPORTED "unsupported token"
%type <index> value expression condition
%type <relation> comparison
%type <direction> direction

%{
static int yylex(YYSTYPE* value, ParserState& state);
static void yyerror(ParserState& state, const char* message);
%}

%%

program:
    PROGRAM IS optional_declarations BEGIN_BLOCK branch END_BLOCK {
        state.program.commands = state.take_block();
    }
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

branch:
    start_branch commands
;

start_branch:
    /* Początek nowego bloku instrukcji. */
    { state.blocks.emplace_back(); }
;

command:
    READ IDENTIFIER SEMICOLON {
        state.blocks.back().push_back(jftt::IoCommand{
            jftt::CommandKind::Read, state.tokens[$1].location, state.tokens[$2]
        });
    }
  | WRITE value SEMICOLON {
        state.blocks.back().push_back(jftt::IoCommand{
            jftt::CommandKind::Write, state.tokens[$1].location, state.tokens[$2]
        });
    }
  | IDENTIFIER ASSIGN expression SEMICOLON {
        state.blocks.back().push_back(jftt::Assignment{
            state.tokens[$1], std::move(state.expressions[$3])
        });
    }
  | IF condition THEN branch optional_else END_IF {
        auto else_branch = state.take_block();
        auto then_branch = state.take_block();
        state.blocks.back().push_back(std::make_unique<jftt::IfCommand>(jftt::IfCommand{
            std::move(state.conditions[$2]), std::move(then_branch), std::move(else_branch)
        }));
    }
  | WHILE condition DO branch END_WHILE {
        auto body = state.take_block();
        state.blocks.back().push_back(std::make_unique<jftt::LoopCommand>(jftt::LoopCommand{
            jftt::LoopKind::While, std::move(state.conditions[$2]), std::move(body)
        }));
    }
  | REPEAT branch UNTIL condition SEMICOLON {
        auto body = state.take_block();
        state.blocks.back().push_back(std::make_unique<jftt::LoopCommand>(jftt::LoopCommand{
            jftt::LoopKind::Repeat, std::move(state.conditions[$4]), std::move(body)
        }));
    }
  | FOR IDENTIFIER FROM value direction value DO branch END_FOR {
        auto body = state.take_block();
        state.blocks.back().push_back(std::make_unique<jftt::ForCommand>(jftt::ForCommand{
            state.tokens[$2], state.tokens[$4], state.tokens[$6], $5, std::move(body)
        }));
    }
;

direction:
    TO     { $$ = jftt::Direction::Up; }
  | DOWNTO { $$ = jftt::Direction::Down; }
;

optional_else:
    start_branch
  | ELSE branch
;

condition:
    value comparison value {
        $$ = state.conditions.size();
        state.conditions.push_back({state.tokens[$1], $2, state.tokens[$3]});
    }
;

comparison:
    EQUAL         { $$ = jftt::Comparison::Equal; }
  | NOT_EQUAL     { $$ = jftt::Comparison::NotEqual; }
  | LESS          { $$ = jftt::Comparison::Less; }
  | LESS_EQUAL    { $$ = jftt::Comparison::LessEqual; }
  | GREATER       { $$ = jftt::Comparison::Greater; }
  | GREATER_EQUAL { $$ = jftt::Comparison::GreaterEqual; }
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
    case Kind::If: return IF;
    case Kind::Then: return THEN;
    case Kind::Else: return ELSE;
    case Kind::EndIf: return END_IF;
    case Kind::While: return WHILE;
    case Kind::Do: return DO;
    case Kind::EndWhile: return END_WHILE;
    case Kind::Repeat: return REPEAT;
    case Kind::Until: return UNTIL;
    case Kind::For: return FOR;
    case Kind::From: return FROM;
    case Kind::To: return TO;
    case Kind::DownTo: return DOWNTO;
    case Kind::EndFor: return END_FOR;
    case Kind::Equal: return EQUAL;
    case Kind::NotEqual: return NOT_EQUAL;
    case Kind::Less: return LESS;
    case Kind::LessEqual: return LESS_EQUAL;
    case Kind::Greater: return GREATER;
    case Kind::GreaterEqual: return GREATER_EQUAL;
    default: return UNSUPPORTED;
    }
}

static void yyerror(ParserState& state, const char* message) {
    state.error = message;
}

jftt::Program jftt::parse(Lexer& lexer) {
    ParserState state{lexer, {}, {}, {}, {}, {}, {}};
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
