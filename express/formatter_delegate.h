#pragma once

#include "express/express_export.h"
#include "express/value.h"

#include <cassert>
#include <charconv>
#include <locale>
#include <sstream>
#include <string>
#include <system_error>

namespace expression {

class EXPRESS_EXPORT FormatterDelegate {
 public:
  virtual ~FormatterDelegate() {}

  virtual void AppendDouble(std::string& str, double value) const {
#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
    char buffer[64];
    auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
    if (result.ec == std::errc{}) {
      str.append(buffer, result.ptr);
      return;
    }
#endif
    // Apple's libc++ implements floating-point std::to_chars but does not
    // define __cpp_lib_to_chars (checked with Apple clang on macOS 26,
    // 2026-11-23), so this branch is the one macOS builds take. It used to be
    // std::to_string, which prints six fixed decimals («70.000000», shown to
    // operators as the interlock of a blocked control command, backlog 1118)
    // and follows the C library's locale. Instead: the shortest precision
    // that reads back to the same value, always with a '.' decimal point.
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    for (int precision = 15; precision <= 17; ++precision) {
      stream.str({});
      stream.precision(precision);
      stream << value;
      std::istringstream check{stream.str()};
      check.imbue(std::locale::classic());
      double parsed = 0;
      if (check >> parsed && parsed == value)
        break;
    }
    str.append(stream.str());
  }

  virtual void AppendString(std::string& str, std::string_view s) const {
    str.reserve(str.size() + s.size() + 2);
    str += '"';
    str += s;
    str += '"';
  }
};

inline void AppendValue(std::string& str,
                        const Value& value,
                        const FormatterDelegate& delegate) {
  switch (value.type()) {
    case Value::Type::String:
      delegate.AppendString(str, static_cast<std::string_view>(value));
      break;
    case Value::Type::Number:
      delegate.AppendDouble(str, static_cast<double>(value));
      break;
    default:
      assert(false);
      break;
  }
}

}  // namespace expression
