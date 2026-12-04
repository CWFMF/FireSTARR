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
void output_no_check(logging::level log_level, std::function<string()> create_msg)
  DEBUG_NOEXCEPT_OFF;
// HACK: if this is a class then we can subclass it for different things
template <logging::level LogLevel, int DefaultCompareValue = 0>
class Output
{
  template <typename... Args>
  inline void output(std::function<string()> create_msg) DEBUG_NOEXCEPT_OFF
  {
    if constexpr (0 == DefaultCompareValue)
    {
      if (should_not_log(LogLevel))
      {
        return;
      }
    }
    else
    {
      if (0 == cmp_)
      {
        return;
      }
    }
    output_no_check(LogLevel, create_msg);
  }
  int cmp_{DefaultCompareValue};

public:
  virtual ~Output() = default;
  Output() = delete;
  Output(Output&& rhs) = delete;
  Output(const Output& rhs) = delete;
  Output& operator=(Output&& rhs) = delete;
  Output& operator=(const Output& rhs) = delete;
  auto operator<=>(const Output& rhs) const noexcept = delete;
  // HACK: log as a side effect of instantiation
  Output(int cmp, std::function<string()> create_msg) : cmp_{cmp} { output(create_msg); }
  Output(std::function<string()> create_msg) : Output(DefaultCompareValue, create_msg) { }
  template <typename... Args>
  Output(int cmp, std::format_string<Args...> format, Args... args)
    : Output(cmp, [&]() { return std::format(format, std::forward<Args>(args)...); })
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
// HACK: dynamically picking log level is a pain without this
int log_at_level(const logging::level log_level, std::function<string()> create_msg);
template <bool Verbose, logging::level LogLevel, logging::level ErrorLevel = LogLevel>
class OutputIf : public Output<ErrorLevel, -1>
{
public:
  OutputIf(int cmp, std::function<string()> create_msg)
    : Output<ErrorLevel, -1>(cmp, create_msg) { }
  OutputIf(std::function<string()> create_msg) : Output<ErrorLevel, -1>(create_msg) { }
  template <typename... Args>
  OutputIf(const int cmp, std::format_string<Args...> format, Args... args) noexcept
    : Output<ErrorLevel, -1>(cmp, format, std::forward<Args>(args)...)
  { }
  template <typename... Args>
  OutputIf(
    const char* name,
    const int cmp,
    std::format_string<Args...> format,
    Args... args
  ) noexcept
    : OutputIf(cmp, format, std::forward<Args>(args)...)
  {
    if constexpr (Verbose)
    {
      Output<LogLevel>("{:s} matches", name);
    }
  }
  OutputIf(const bool lhs, const bool rhs, const char* name) noexcept
    : OutputIf(
        name,
        cmp_as_int(lhs, rhs),
        "Expected {:s} to be {:s} but got {:s}",
        name,
        bool_as_char(lhs),
        bool_as_char(rhs)
      )
  { }
  OutputIf(const char* lhs, const char* rhs, const char* name) noexcept
    : OutputIf(name, strcmp(lhs, rhs), "Expected {:s} to be {:s} got {:s}", name, rhs, lhs)
  { }
  template <typename T>
  OutputIf(const T lhs, const T rhs, const char* name) noexcept
    : OutputIf(name, cmp_as_int(lhs, rhs), "Expected {:s} to be {} but got {}", name, rhs, lhs)
  { }
  template <class T>
    requires HasValue<T>
  OutputIf(const T lhs, const T rhs, const char* name) DEBUG_NOEXCEPT_OFF
    : OutputIf(as_value(lhs), as_value(rhs), name)
  { }
};
// HACK: should act the same but name reads better
using check_fatal = OutputIf<false, logging::level::fatal>;
using check_equal = OutputIf<false, logging::level::fatal>;
using compare_equal = OutputIf<false, logging::level::error>;
template <logging::level LogLevel>
using check_equal_verbose = OutputIf<true, LogLevel, logging::level::fatal>;
template <logging::level LogLevel>
using compare_equal_verbose = OutputIf<true, LogLevel, logging::level::error>;
template <logging::level LogLevel>
class check_by_tolerance : public OutputIf<false, LogLevel>
{
public:
  template <typename... Args>
  check_by_tolerance(
    const MathSize epsilon,
    const MathSize lhs,
    const MathSize rhs,
    std::format_string<Args...> format,
    Args... args
  ) noexcept
    : OutputIf<false, LogLevel>(abs(lhs - rhs) >= epsilon, format, std::forward<Args>(args)...)
  { }
  check_by_tolerance(
    const MathSize epsilon,
    const MathSize lhs,
    const MathSize rhs,
    const char* name
  ) noexcept
    : check_by_tolerance(
        epsilon,
        lhs,
        rhs,
        "Difference too big for {:s}: ({:g} > {:g}) for {:g} vs {:g}",
        name,
        lhs - rhs,
        epsilon,
        rhs,
        lhs
      )
  { }
};
using check_tolerance = check_by_tolerance<logging::level::fatal>;
using compare_tolerance = check_by_tolerance<logging::level::error>;
}
#endif
