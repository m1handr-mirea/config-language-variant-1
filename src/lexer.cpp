#include "lexer.hpp"

#include <string>

namespace {
bool digit(char byte) {
    return byte >= '0' && byte <= '9';
}

bool nameCharacter(char byte) {
    return (byte >= 'a' && byte <= 'z') || byte == '_';
}

bool whitespace(char byte) {
    return byte == ' ' || byte == '\t' || byte == '\r' || byte == '\n' || byte == '\v' || byte == '\f';
}
}

char Lexer::peek(std::size_t offset) const {
    return offset < input_.size() - index_ ? input_[index_ + offset] : '\0';
}

void Lexer::advance() {
    if (input_[index_++] == '\n') {
        cursor_.lines();
    } else {
        cursor_.columns();
    }
}

void Lexer::skipTrivia() {
    while (index_ < input_.size()) {
        if (whitespace(peek())) {
            advance();
        } else if (peek() == '#') {
            while (index_ < input_.size() && peek() != '\n') {
                advance();
            }
        } else if (peek() == '%' && peek(1) == '{') {
            const Position start{cursor_.line, cursor_.column};
            advance();
            advance();
            while (index_ < input_.size() && !(peek() == '%' && peek(1) == '}')) {
                advance();
            }
            if (index_ == input_.size()) {
                throw SourceError(start, "unterminated block comment");
            }
            advance();
            advance();
        } else {
            break;
        }
    }
}

void Lexer::scanNumber() {
    if (peek() == '-') {
        advance();
    }
    while (digit(peek())) {
        advance();
    }
    const bool arrayElement = !delimiters_.empty() && delimiters_.back() == '{';
    // Inside arrays a lone trailing dot belongs to the element delimiter.
    if (peek() == '.' && (!arrayElement || digit(peek(1)) || peek(1) == '.' ||
                          peek(1) == 'e' || peek(1) == 'E')) {
        advance();
        while (digit(peek())) {
            advance();
        }
    }
    if (peek() == 'e' || peek() == 'E') {
        const Position exponent{cursor_.line, cursor_.column};
        advance();
        if (peek() == '+' || peek() == '-') {
            advance();
        }
        if (!digit(peek())) {
            throw SourceError(exponent, "expected digits in the exponent");
        }
        while (digit(peek())) {
            advance();
        }
    }
}

config::Parser::symbol_type Lexer::next() {
    using config::Parser;
    skipTrivia();
    const auto start = cursor_;
    const auto begin = index_;
    if (index_ == input_.size()) {
        return Parser::make_END({start, cursor_});
    }

    const char first = peek();
    const std::size_t sign = first == '-' ? 1 : 0;
    if (digit(peek(sign)) || (peek(sign) == '.' && digit(peek(sign + 1)))) {
        scanNumber();
        return Parser::make_NUMBER(std::string(input_.substr(begin, index_ - begin)), {start, cursor_});
    }
    if (nameCharacter(first)) {
        do {
            advance();
        } while (nameCharacter(peek()));
        const auto text = input_.substr(begin, index_ - begin);
        if (text == "is") {
            return Parser::make_IS({start, cursor_});
        }
        return Parser::make_NAME(std::string(text), {start, cursor_});
    }

    advance();
    const Parser::location_type location{start, cursor_};
    switch (first) {
        case '{':
            delimiters_.push_back('{');
            return Parser::make_LBRACE(location);
        case '}':
            if (!delimiters_.empty() && delimiters_.back() == '{') {
                delimiters_.pop_back();
            }
            return Parser::make_RBRACE(location);
        case '!':
            if (peek() == '(') {
                advance();
                delimiters_.push_back('(');
                return Parser::make_EXPR({start, cursor_});
            }
            break;
        case '(':
            delimiters_.push_back('(');
            return Parser::make_LPAREN(location);
        case ')':
            if (!delimiters_.empty() && delimiters_.back() == '(') {
                delimiters_.pop_back();
            }
            return Parser::make_RPAREN(location);
        case '.': return Parser::make_DOT(location);
        case ';': return Parser::make_SEMICOLON(location);
        case '+': return Parser::make_PLUS(location);
    }
    throw SourceError({start.line, start.column}, "unexpected character");
}
