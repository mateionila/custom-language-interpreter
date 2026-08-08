#include "value.hpp"

#include <array>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <limits>
#include <ostream>
#include <sstream>

namespace lox {

bool isNil(const Value& value) {
    return std::holds_alternative<std::monostate>(value);
}

bool isTruthy(const Value& value) {
    if (isNil(value)) {
        return false;
    }
    if (const auto boolean = std::get_if<bool>(&value)) {
        return *boolean;
    }
    return true;
}

bool valuesEqual(const Value& left, const Value& right) {
    if (left.index() != right.index()) {
        return false;
    }
    if (isNil(left)) {
        return true;
    }
    if (const auto boolean = std::get_if<bool>(&left)) {
        return *boolean == std::get<bool>(right);
    }
    return std::get<double>(left) == std::get<double>(right);
}

std::string valueToString(const Value& value) {
    if (isNil(value)) {
        return "nil";
    }
    if (const auto boolean = std::get_if<bool>(&value)) {
        return *boolean ? "true" : "false";
    }

    const double number = std::get<double>(value);
    std::array<char, 64> buffer{};
    const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), number);
    if (result.ec == std::errc{}) {
        return std::string(buffer.data(), result.ptr);
    }

    std::ostringstream output;
    output << std::setprecision(std::numeric_limits<double>::max_digits10) << number;
    return output.str();
}

std::ostream& operator<<(std::ostream& output, const Value& value) {
    return output << valueToString(value);
}

}
