#pragma once

#include "parser.hpp"

#include <string_view>
#include <vector>

class Lexer {
public:
    explicit Lexer(std::string_view input) : input_(input) {}
    config::Parser::symbol_type next();

private:
    char peek(std::size_t offset = 0) const;
    void advance();
    void skipTrivia();
    void scanNumber();

    std::string_view input_;
    std::size_t index_ = 0;
    config::position cursor_;
    std::vector<char> delimiters_;
};
