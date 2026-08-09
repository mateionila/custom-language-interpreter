#include "value.hpp"

#include "chunk.hpp"

#include <array>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <limits>
#include <ostream>
#include <sstream>

namespace custom_lang {

bool isNone(const Value& value) {
    return std::holds_alternative<std::monostate>(value);
}

bool valuesEqual(const Value& left, const Value& right) {
    if (left.index() != right.index()) {
        return false;
    }
    if (isNone(left)) {
        return true;
    }
    if (const auto boolean = std::get_if<bool>(&left)) {
        return *boolean == std::get<bool>(right);
    }
    if (const auto number = std::get_if<double>(&left)) {
        return *number == std::get<double>(right);
    }
    if (const auto function = std::get_if<FunctionPtr>(&left)) {
        return *function == std::get<FunctionPtr>(right);
    }
    if (const auto closure = std::get_if<ClosurePtr>(&left)) {
        return *closure == std::get<ClosurePtr>(right);
    }
    return std::get<NativeFunctionPtr>(left) == std::get<NativeFunctionPtr>(right);
}

std::string valueToString(const Value& value) {
    if (isNone(value)) {
        return "none";
    }
    if (const auto boolean = std::get_if<bool>(&value)) {
        return *boolean ? "true" : "false";
    }

    if (const auto function = std::get_if<FunctionPtr>(&value)) {
        if ((*function)->name.empty()) {
            return "<fn>";
        }
        return "<fn " + (*function)->name + ">";
    }
    if (const auto closure = std::get_if<ClosurePtr>(&value)) {
        if ((*closure)->function->name.empty()) {
            return "<fn>";
        }
        return "<fn " + (*closure)->function->name + ">";
    }
    if (const auto native = std::get_if<NativeFunctionPtr>(&value)) {
        return "<native fn " + (*native)->name + ">";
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
