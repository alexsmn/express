#include "express/formatter_delegate.h"

#include <gtest/gtest.h>

#include <clocale>
#include <string>

namespace expression {
namespace {

std::string FormatDouble(double value) {
  std::string str;
  FormatterDelegate{}.AppendDouble(str, value);
  return str;
}

// A formatted number is shown to operators (the interlock of a blocked
// control command quotes its formula) and may be parsed back, so it must be
// both short and exact. The fallback used to be std::to_string: «70.000000».
TEST(FormatterDelegateTest, AppendsTheShortestExactForm) {
  EXPECT_EQ(FormatDouble(70), "70");
  EXPECT_EQ(FormatDouble(0.1), "0.1");
  EXPECT_EQ(FormatDouble(-2.5), "-2.5");
  EXPECT_EQ(std::stod(FormatDouble(1.0 / 3.0)), 1.0 / 3.0);
}

// A Qt application adopts the environment's locale, where a Russian one makes
// the C library print «70,5». The formula syntax needs a '.'.
TEST(FormatterDelegateTest, IgnoresTheCLocale) {
  const std::string previous = std::setlocale(LC_NUMERIC, nullptr);
  if (!std::setlocale(LC_NUMERIC, "ru_RU.UTF-8") &&
      !std::setlocale(LC_NUMERIC, "de_DE.UTF-8")) {
    GTEST_SKIP() << "no locale with a decimal comma installed";
  }
  const std::string formatted = FormatDouble(70.5);
  std::setlocale(LC_NUMERIC, previous.c_str());
  EXPECT_EQ(formatted, "70.5");
}

}  // namespace
}  // namespace expression
