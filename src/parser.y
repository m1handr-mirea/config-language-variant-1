%skeleton "lalr1.cc"
%require "3.8"
%define api.namespace {config}
%define api.parser.class {Parser}
%define api.value.type variant
%define api.token.constructor
%define parse.error detailed
%define parse.lac full
%locations

%code requires {
    #include "syntax.hpp"
    class Lexer;
}

%param {Lexer& lexer}
%parse-param {Document& document}

%code {
    #include "lexer.hpp"

    static config::Parser::symbol_type yylex(Lexer& lexer) {
        return lexer.next();
    }

    static Position start(const config::Parser::location_type& loc) {
        return {loc.begin.line, loc.begin.column};
    }
}

%token <std::string> NUMBER "number" NAME "name"
%token IS "is" SEMICOLON ";" LBRACE "{" RBRACE "}" DOT "."
%token EXPR "!(" LPAREN "(" RPAREN ")" PLUS "+"
%token END 0 "end of file"

%nterm <std::string> identifier
%nterm <Node> value operand
%nterm <std::vector<Node>> elements operands

%%
document:
    %empty
  | document value                        { document.push_back({{}, $2.position, std::move($2)}); }
  | document identifier "is" value ";"    { document.push_back({std::move($2), start(@2), std::move($4)}); }
  ;

identifier:
    NAME                                   { $$ = std::move($1); }
  | "is"                                   { $$ = "is"; }
  ;

value:
    NUMBER                                 { $$ = {NodeKind::number, start(@1), std::move($1), {}}; }
  | "{" elements "}"                       { $$ = {NodeKind::array, start(@1), {}, std::move($2)}; }
  | "!(" operands ")"                      { $$ = {NodeKind::expression, start(@1), {}, std::move($2)}; }
  ;

elements:
    %empty                                 { $$ = {}; }
  | elements value "."                     { $1.push_back(std::move($2)); $$ = std::move($1); }
  ;

operands:
    operand                                { $$.push_back(std::move($1)); }
  | operands operand                       { $1.push_back(std::move($2)); $$ = std::move($1); }
  ;

operand:
    value                                  { $$ = std::move($1); }
  | identifier                             { $$ = {NodeKind::word, start(@1), std::move($1), {}}; }
  | identifier "(" ")"                     { $$ = {NodeKind::function, start(@1), std::move($1), {}}; }
  | "+"                                    { $$ = {NodeKind::add, start(@1), {}, {}}; }
  ;
%%

void config::Parser::error(const location_type& location, const std::string& message) {
    throw SourceError(start(location), message);
}
