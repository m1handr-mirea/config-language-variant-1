#include "evaluator.hpp"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <locale>
#include <ostream>
#include <sstream>
#include <unordered_map>

namespace {
using Constants = std::unordered_map<std::string, Value>;

std::string jsonNumber(const std::string& literal) {
    const std::size_t signLength = literal.front() == '-' ? 1 : 0;
    const auto exponent = literal.find_first_of("eE");
    const auto mantissaEnd = std::min(exponent, literal.size());
    const auto point = literal.find('.');
    const auto integerEnd = std::min(point, mantissaEnd);

    auto integerStart = signLength;
    while (integerStart + 1 < integerEnd && literal[integerStart] == '0') {
        ++integerStart;
    }

    std::string result = literal.substr(0, signLength);
    result += integerStart == integerEnd ? "0" : literal.substr(integerStart, integerEnd - integerStart);
    if (point < mantissaEnd) {
        result += literal.substr(point, mantissaEnd - point);
        if (point + 1 == mantissaEnd) {
            result += '0';
        }
    }
    result += literal.substr(mantissaEnd);
    return result;
}

long double arithmeticNumber(const Value& value, Position position) {
    const auto* text = std::get_if<std::string>(&value.data);
    if (!text) {
        throw SourceError(position, "operation requires numeric operands");
    }
    errno = 0;
    const auto number = std::strtold(text->c_str(), nullptr);
    if (errno == ERANGE || !std::isfinite(number)) {
        throw SourceError(position, "number is outside the arithmetic range");
    }
    return number;
}

Value apply(const Node& operation, Value left, const Value& right) {
    const auto a = arithmeticNumber(left, operation.position);
    const auto b = arithmeticNumber(right, operation.position);
    if (operation.text == "min") {
        return a <= b ? std::move(left) : right;
    }
    if (operation.text == "mod" && b == 0) {
        throw SourceError(operation.position, "modulo by zero");
    }
    const auto result = operation.kind == NodeKind::add ? a + b : std::fmod(a, b);
    if (!std::isfinite(result)) {
        throw SourceError(operation.position, "arithmetic result is outside the supported range");
    }

    std::ostringstream number;
    number.imbue(std::locale::classic());
    number << std::setprecision(std::numeric_limits<long double>::max_digits10) << result;
    return {number.str()};
}

Value evaluateValue(const Node& node, const Constants& constants);

Value evaluateExpression(const Node& expression, const Constants& constants) {
    Value::Array stack;
    for (const auto& item : expression.children) {
        if (item.kind == NodeKind::word) {
            const auto constant = constants.find(item.text);
            if (constant != constants.end()) {
                stack.push_back(constant->second);
                continue;
            }
        }

        const bool namedOperation = item.kind == NodeKind::word || item.kind == NodeKind::function;
        if (item.kind == NodeKind::add || (namedOperation && (item.text == "mod" || item.text == "min"))) {
            if (stack.size() < 2) {
                throw SourceError(item.position, "expected two operands for this operation");
            }
            auto right = std::move(stack.back());
            stack.pop_back();
            stack.back() = apply(item, std::move(stack.back()), right);
        } else if (item.kind == NodeKind::word) {
            throw SourceError(item.position, "unknown constant '" + item.text + "'");
        } else if (item.kind == NodeKind::function) {
            throw SourceError(item.position, "unknown function '" + item.text + "'");
        } else {
            stack.push_back(evaluateValue(item, constants));
        }
    }
    if (stack.size() != 1) {
        throw SourceError(expression.position, "expression must leave exactly one value");
    }
    return std::move(stack.back());
}

Value evaluateValue(const Node& node, const Constants& constants) {
    switch (node.kind) {
        case NodeKind::number:
            return {jsonNumber(node.text)};
        case NodeKind::array: {
            Value::Array values;
            values.reserve(node.children.size());
            for (const auto& child : node.children) {
                values.push_back(evaluateValue(child, constants));
            }
            return {std::move(values)};
        }
        case NodeKind::expression:
            return evaluateExpression(node, constants);
        default:
            throw std::logic_error("unexpected value node");
    }
}
}

Value evaluate(const Document& document) {
    Constants constants;
    Value::Array values;
    for (const auto& statement : document) {
        if (statement.name.empty()) {
            values.push_back(evaluateValue(statement.value, constants));
        } else {
            if (constants.find(statement.name) != constants.end()) {
                throw SourceError(statement.position, "duplicate constant '" + statement.name + "'");
            }
            constants.emplace(statement.name, evaluateValue(statement.value, constants));
        }
    }
    if (values.size() == 1) {
        return std::move(values.front());
    }
    return {std::move(values)};
}

void writeJson(std::ostream& output, const Value& value) {
    if (const auto* number = std::get_if<std::string>(&value.data)) {
        output << *number;
        return;
    }

    output << '[';
    const auto& elements = std::get<Value::Array>(value.data);
    for (std::size_t i = 0; i < elements.size(); ++i) {
        if (i > 0) {
            output << ", ";
        }
        writeJson(output, elements[i]);
    }
    output << ']';
}
