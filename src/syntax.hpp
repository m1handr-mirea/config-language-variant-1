#pragma once

#include <stdexcept>
#include <string>
#include <vector>

struct Position {
    int line = 1;
    int column = 1;
};

class SourceError : public std::runtime_error {
public:
    SourceError(Position where, const std::string& message)
        : std::runtime_error(message), position(where) {}

    Position position;
};

enum class NodeKind { number, array, expression, word, function, add };

struct Node {
    NodeKind kind;
    Position position;
    std::string text;
    std::vector<Node> children;
};

struct Statement {
    std::string name;
    Position position;
    Node value;
};

using Document = std::vector<Statement>;
