#pragma once

#include <iosfwd>
#include <memory>
#include <string>
#include <variant>

namespace custom_lang {

struct Function;
struct Closure;
struct NativeFunction;

using FunctionPtr = std::shared_ptr<Function>;
using ClosurePtr = std::shared_ptr<Closure>;
using NativeFunctionPtr = std::shared_ptr<NativeFunction>;
using Value = std::variant<std::monostate, bool, double, FunctionPtr, ClosurePtr,
                           NativeFunctionPtr>;

bool isNone(const Value& value);
bool valuesEqual(const Value& left, const Value& right);
std::string valueToString(const Value& value);
std::ostream& operator<<(std::ostream& output, const Value& value);

}
