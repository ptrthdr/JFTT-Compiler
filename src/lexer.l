%option reentrant noyywrap nounput noinput nodefault never-interactive

%{
#include "lexer.hpp"

#include <limits>
#include <stdexcept>

namespace jftt {

struct LexerState {
    yyscan_t scanner = nullptr;
    SourceLocation start;
    SourceLocation next;

    void advance(std::string_view text) {
        start = next;
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '\r' || text[i] == '\n') {
                if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n') {
                    ++i;
                }
                ++next.line;
                next.column = 1;
            } else {
                ++next.column;
            }
        }
    }

    ~LexerState();
};

} // namespace jftt

using jftt::TokenKind;

#define YY_EXTRA_TYPE jftt::LexerState*
#define YY_DECL static jftt::Token scan_token(yyscan_t yyscanner)
#define YY_USER_ACTION yyextra->advance({yytext, static_cast<std::size_t>(yyleng)});
#define TOKEN(kind) return {TokenKind::kind, std::string(yytext, yyleng), yyextra->start}
%}

%%

[ \t\r\n]+     { /* Pomiń białe znaki. */ }
#[^\r\n]*       { /* Pomiń komentarz do końca wiersza. */ }

"PROCEDURE"    { TOKEN(Procedure); }
"PROGRAM"      { TOKEN(Program); }
"IS"           { TOKEN(Is); }
"BEGIN"        { TOKEN(Begin); }
"END"          { TOKEN(End); }
"READ"         { TOKEN(Read); }
"WRITE"        { TOKEN(Write); }
"IF"           { TOKEN(If); }
"THEN"         { TOKEN(Then); }
"ELSE"         { TOKEN(Else); }
"ENDIF"        { TOKEN(EndIf); }
"WHILE"        { TOKEN(While); }
"DO"           { TOKEN(Do); }
"ENDWHILE"     { TOKEN(EndWhile); }
"REPEAT"       { TOKEN(Repeat); }
"UNTIL"        { TOKEN(Until); }
"FOR"          { TOKEN(For); }
"FROM"         { TOKEN(From); }
"TO"           { TOKEN(To); }
"DOWNTO"       { TOKEN(DownTo); }
"ENDFOR"       { TOKEN(EndFor); }
"I"            { TOKEN(InputParameter); }
"O"            { TOKEN(OutputParameter); }
"T"            { TOKEN(ArrayParameter); }

":="           { TOKEN(Assign); }
"+"            { TOKEN(Plus); }
"-"            { TOKEN(Minus); }
"*"            { TOKEN(Multiply); }
"/"            { TOKEN(Divide); }
"%"            { TOKEN(Modulo); }
"="            { TOKEN(Equal); }
"!="           { TOKEN(NotEqual); }
">"            { TOKEN(Greater); }
"<"            { TOKEN(Less); }
">="           { TOKEN(GreaterEqual); }
"<="           { TOKEN(LessEqual); }
"("            { TOKEN(LeftParen); }
")"            { TOKEN(RightParen); }
"["            { TOKEN(LeftBracket); }
"]"            { TOKEN(RightBracket); }
","            { TOKEN(Comma); }
":"            { TOKEN(Colon); }
";"            { TOKEN(Semicolon); }

[_a-z]+        { TOKEN(Identifier); }
[0-9]+         { TOKEN(Number); }
[A-Z]+         { TOKEN(Invalid); }
.              { TOKEN(Invalid); }
<<EOF>>        { return {TokenKind::EndOfInput, {}, yyextra->next}; }

%%

namespace jftt {

LexerState::~LexerState() {
    if (scanner != nullptr) {
        yylex_destroy(scanner);
    }
}

Lexer::Lexer(std::string_view source) : state_(std::make_unique<LexerState>()) {
    constexpr std::string_view utf8_bom = "\xEF\xBB\xBF";
    if (source.substr(0, utf8_bom.size()) == utf8_bom) {
        source.remove_prefix(utf8_bom.size());
    }
    if (source.size() > static_cast<std::size_t>(std::numeric_limits<int>::max() - 2)) {
        throw std::length_error("Source is too large for the lexer");
    }
    if (yylex_init_extra(state_.get(), &state_->scanner) != 0) {
        throw std::runtime_error("Cannot initialize the lexer");
    }
    yy_scan_bytes(source.empty() ? "" : source.data(),
                  static_cast<int>(source.size()), state_->scanner);
}

Lexer::~Lexer() = default;

Token Lexer::next() {
    return scan_token(state_->scanner);
}

} // namespace jftt
