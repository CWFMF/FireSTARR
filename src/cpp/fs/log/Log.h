/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef FS_LOG_H
#define FS_LOG_H
#include "../stdafx.h"
#include <cmath>
#include <compare>
#include <concepts>
#include <cstdlib>
#include <exception>
#include <format>
#include "../util/Util.h"
#ifdef NDEBUG
#define DEBUG_NOEXCEPT_OFF noexcept
#else
#define DEBUG_NOEXCEPT_OFF
#endif
namespace fs::logging
{
enum class level
{
  silent = 0,
  fatal = 1,
  error = 2,
  warning = 3,
  note = 4,
  info = 5,
  debug = 6,
  verbose = 7,
  extensive = 8,
  min = silent,
  max = extensive
};
void set_log_level(const logging::level log_level) noexcept;
void increase_log_level() noexcept;
void decrease_log_level() noexcept;
logging::level get_log_level() noexcept;
inline bool should_log(const logging::level log_level) noexcept
{
  return get_log_level() >= log_level;
}
inline bool should_not_log(const logging::level log_level) noexcept
{
  return get_log_level() < log_level;
}
int open_log_file(const char* filename) noexcept;
int close_log_file() noexcept;
// use [[nodiscard]] so we notice if output is used directly somewhere
// since we're not checking log level at this point the message can be resolved to a string
[[nodiscard]] string output_no_check(logging::level log_level, const string msg) DEBUG_NOEXCEPT_OFF;
template <typename... Args>
[[nodiscard]] inline string output_no_check(
  logging::level log_level,
  std::format_string<Args...> format,
  Args... args
) DEBUG_NOEXCEPT_OFF
{
  return output_no_check(log_level, std::format(format, std::forward<Args>(args)...));
}
// HACK: if this is a class then we can subclass it for different things
template <logging::level LogLevel, int DefaultCompareValue = 0>
class Output
{
  template <typename... Args>
  [[nodiscard]] inline string output(std::format_string<Args...> format, Args... args)
    DEBUG_NOEXCEPT_OFF
  {
    if constexpr (0 == DefaultCompareValue)
    {
      if (should_not_log(LogLevel))
      {
        return "";
      }
    }
    else
    {
      if (0 == cmp_)
      {
        return "";
      }
    }
    return output_no_check(LogLevel, format, std::forward<Args>(args)...);
  }
  int cmp_{DefaultCompareValue};
  string message_;

public:
  virtual ~Output() = default;
  Output() = delete;
  Output(Output&& rhs) = delete;
  Output(const Output& rhs) = delete;
  Output& operator=(Output&& rhs) = delete;
  Output& operator=(const Output& rhs) = delete;
  auto operator<=>(const Output& rhs) const noexcept = delete;
  // HACK: log as a side effect of instantiation
  template <typename... Args>
  Output(int cmp, std::format_string<Args...> format, Args... args)
    : cmp_{cmp}, message_{output(format, std::forward<Args>(args)...)}
  { }
  // HACK: log as a side effect of instantiation
  template <typename... Args>
  Output(std::format_string<Args...> format, Args... args)
    : Output(DefaultCompareValue, format, std::forward<Args>(args)...)
  { }
  template <typename... Args>
  Output(const std::exception& ex, std::format_string<Args...> format, Args... args)
    : Output(-1, format, std::forward<Args>(args)...)
  {
    throw ex;
  }
  Output(const std::exception& ex) noexcept : Output(ex, "{}", ex.what()) { }
  // automatic conversion to int
  constexpr operator int() const noexcept { return cmp_; }
};
// HACK: differentiate lower case same as other levels vs upper case class name
template <logging::level LogLevel>
using output = Output<LogLevel>;
using extensive = Output<logging::level::extensive>;
using verbose = Output<logging::level::verbose>;
using debug = Output<logging::level::debug>;
using info = Output<logging::level::info>;
using note = Output<logging::level::note>;
using warning = Output<logging::level::warning>;
using error = Output<logging::level::error, -1>;
using fatal = Output<logging::level::fatal, -1>;
// HACK: should act the same but name reads better
using fatal_if = Output<logging::level::fatal, -1>;
template <typename... Args>
inline constexpr void check_fatal(bool condition, std::format_string<Args...> format, Args... args)
  DEBUG_NOEXCEPT_OFF
{
  fatal_if(condition, format, std::forward<Args>(args)...);
}
template <typename T>
inline void check_equal(const T lhs, const T rhs, const char* name) DEBUG_NOEXCEPT_OFF
{
  check_fatal(lhs != rhs, "Expected {:s} to be {} but got {}", name, rhs, lhs);
}
inline void check_equal(const char* lhs, const char* rhs, const char* name) DEBUG_NOEXCEPT_OFF
{
  check_fatal(0 != strcmp(lhs, rhs), "Expected {:s} to be {:s} got {:s}", name, rhs, lhs);
}
inline void check_equal(const bool lhs, const bool rhs, const char* name) DEBUG_NOEXCEPT_OFF
{
  check_fatal(
    lhs != rhs, "Expected {:s} to be {:s} but got {:s}", name, bool_as_char(lhs), bool_as_char(rhs)
  );
}
template <typename T>
inline int compare_equal(const T lhs, const T rhs, const char* name) DEBUG_NOEXCEPT_OFF
{
  const int cmp = cmp_as_int(lhs, rhs);
  if (0 != cmp)
  {
    logging::error("Expected {:s} to be {} but got {}", name, rhs, lhs);
  }
  return cmp;
}
template <class T>
  requires HasValue<T>
inline int compare_equal(const T lhs, const T rhs, const char* name) DEBUG_NOEXCEPT_OFF
{
  return compare_equal(as_value(lhs), as_value(rhs), name);
}
inline int compare_equal(const char* lhs, const char* rhs, const char* name) DEBUG_NOEXCEPT_OFF
{
  const int cmp = strcmp(lhs, rhs);
  if (0 != cmp)
  {
    logging::error("Expected {:s} to be {:s} got {:s}", name, rhs, lhs);
  }
  return cmp;
}
inline int compare_equal(const bool lhs, const bool rhs, const char* name) DEBUG_NOEXCEPT_OFF
{
  const int cmp = cmp_as_int(lhs, rhs);
  if (0 != cmp)
  {
    logging::error(
      "Expected {:s} to be {:s} but got {:s}", name, bool_as_char(lhs), bool_as_char(rhs)
    );
  }
  return cmp;
}
template <logging::level LogLevel, class V>
inline void check_equal_verbose(const V& lhs, const V& rhs, const char* name) DEBUG_NOEXCEPT_OFF
{
  check_equal(lhs, rhs, name);
  std::ignore = Output<LogLevel>("{:s} matches", name);
}
template <logging::level LogLevel, class V>
inline int compare_equal_verbose(const V& lhs, const V& rhs, const char* name) DEBUG_NOEXCEPT_OFF
{
  auto r = compare_equal(lhs, rhs, name);
  std::ignore = Output<LogLevel>("{:s} matches", name);
  return r;
}
inline void check_tolerance(
  const MathSize epsilon,
  const MathSize lhs,
  const MathSize rhs,
  const char* name
) DEBUG_NOEXCEPT_OFF
{
  const auto difference = abs(lhs - rhs);
  check_fatal(
    difference >= epsilon,
    "Difference too big for {:s}: ({:g} > {:g}) for {:g} vs {:g}",
    name,
    difference,
    epsilon,
    rhs,
    lhs
  );
}
inline int compare_tolerance(
  const MathSize epsilon,
  const MathSize lhs,
  const MathSize rhs,
  const char* name
) DEBUG_NOEXCEPT_OFF
{
  const auto difference = lhs - rhs;
  if (abs(difference) >= epsilon)
  {
    logging::error(
      "Difference too big for {:s}: ({:g} > {:g}) for {:g} vs {:g}",
      name,
      difference,
      epsilon,
      rhs,
      lhs
    );
    return lhs < rhs ? -1 : 1;
  }
  return 0;
}
}
#endif
