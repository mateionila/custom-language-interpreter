#pragma once

#include <iosfwd>
#include <string>
#include <variant>

namespace lox {

using Value = std::variant<std::monostate, bool, double>;

bool isNil(const Value& value);
bool isTruthy(const Value& value);
bool valuesEqual(const Value& left, const Value& right);
std::string valueToString(const Value& value);
std::ostream& operator<<(std::ostream& output, const Value& value);

}
