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
void output_no_check(logging::level log_level, const string msg) DEBUG_NOEXCEPT_OFF;
// HACK: if this is a class then we can subclass it for different things
template <
  logging::level LogLevel,
  int DefaultCompareValue = 0,
  logging::level ErrorLevel = LogLevel>
class Output
{
  template <typename F, typename... Args>
    requires StringFunction<F>
  inline void output(const F& create_msg) DEBUG_NOEXCEPT_OFF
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
    output_no_check(LogLevel, create_msg());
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
  template <class F>
    requires StringFunction<F>
  Output(const F& create_msg, int cmp = DefaultCompareValue) : cmp_{cmp}
  {
    output(create_msg);
  }
  template <typename... Args>
  Output(int cmp, std::format_string<Args...> format, Args... args)
    : Output([&]() -> string { return std::format(format, std::forward<Args>(args)...); }, cmp)
  { }
  // uses DefaultCompareValue
  template <typename... Args>
  Output(std::format_string<Args...> format, Args... args)
    : Output([&]() -> string { return std::format(format, std::forward<Args>(args)...); })
  { }
  template <class F, typename... Args>
    requires StringFunction<F>
  Output(const F& create_message, const std::exception& ex) : Output(create_message, -1)
  {
    throw ex;
  }
  template <typename... Args>
  Output(const std::exception& ex, std::format_string<Args...> format, Args... args)
    : Output([&]() -> string { return std::format(format, std::forward<Args>(args)...); }, ex)
  { }
  Output(const std::exception& ex) noexcept : Output([&]() -> string { return ex.what(); }, ex) { }
  // automatic conversion to int
  constexpr operator int() const noexcept { return cmp_; }
};
// use class to hide other constructors for things that are supposed to be comparisons
template <
  logging::level LogLevel,
  int DefaultCompareValue = 0,
  logging::level ErrorLevel = LogLevel>
class OutputIf : public Output<LogLevel, DefaultCompareValue, ErrorLevel>
{
public:
  // OutputIf functions
  template <class F>
    requires StringFunction<F>
  OutputIf(const int cmp, const F& create_message) noexcept
    : Output<LogLevel, -1, LogLevel>(create_message, cmp)
  { }
  template <typename... Args>
  OutputIf(const int cmp, std::format_string<Args...> format, Args... args) noexcept
    : OutputIf<LogLevel, DefaultCompareValue, ErrorLevel>(cmp, [&]() {
        return std::format(format, std::forward<Args>(args)...);
      })
  { }
  ///////////////
  // use function returning name for comparison failure message
  template <class F>
    requires StringFunction<F>
  OutputIf(const bool lhs, const bool rhs, const F& get_name) noexcept
    : OutputIf(cmp_as_int(lhs, rhs), [&]() {
        return std::format(
          "Expected {:s} to be {:s} but got {:s}", get_name(), bool_as_char(lhs), bool_as_char(rhs)
        );
      })
  { }
  template <class F>
    requires StringFunction<F>
  OutputIf(const char* lhs, const char* rhs, const F& get_name) noexcept
    : OutputIf(strcmp(lhs, rhs), [&]() {
        return std::format("Expected {:s} to be {:s} got {:s}", get_name(), rhs, lhs);
      })
  { }
  template <class F, typename T>
    requires StringFunction<F>
  OutputIf(const T lhs, const T rhs, const F& get_name) noexcept
    : OutputIf(cmp_as_int(lhs, rhs), [&]() {
        return std::format("Expected {:s} to be {} but got {}", get_name(), rhs, lhs);
      })
  { }
  template <class F, class T>
    requires StringFunction<F> && HasValue<T>
  OutputIf(const T lhs, const T rhs, const F& get_name) DEBUG_NOEXCEPT_OFF
    : OutputIf(as_value(lhs), as_value(rhs), get_name)
  { }
  ///////////////
  // convert constant name into function returning it
  OutputIf(const bool lhs, const bool rhs, const char* name) noexcept
    : OutputIf(lhs, rhs, [&]() -> string { return name; })
  { }
  OutputIf(const char* lhs, const char* rhs, const char* name) noexcept
    : OutputIf(lhs, rhs, [&]() -> string { return name; })
  { }
  template <typename T>
  OutputIf(const T lhs, const T rhs, const char* name) noexcept
    : OutputIf(lhs, rhs, [&]() -> string { return name; })
  { }
  template <class T>
    requires HasValue<T>
  OutputIf(const T lhs, const T rhs, const char* name) DEBUG_NOEXCEPT_OFF
    : OutputIf(lhs, rhs, [&]() -> string { return name; })
  { }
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
template <class F>
  requires StringFunction<F>
static int log_at_level(const logging::level log_level, const F& create_msg)
{
  switch (log_level)
  {
    case logging::level::extensive:
      return extensive(create_msg);
    case logging::level::verbose:
      return verbose(create_msg);
    case logging::level::debug:
      return debug(create_msg);
    case logging::level::info:
      return info(create_msg);
    case logging::level::note:
      return note(create_msg);
    case logging::level::warning:
      return warning(create_msg);
    case logging::level::error:
      return error(create_msg);
    case logging::level::fatal:
      return fatal(create_msg);
    case logging::level::silent:
      return 0;
  }
  // should be no way to get this far, so this is an error
  return -1;
}
// HACK: should act the same but name reads better
using check_fatal = OutputIf<logging::level::fatal, -1>;
using check_equal = OutputIf<logging::level::fatal, -1>;
using compare_equal = OutputIf<logging::level::error, -1>;
template <logging::level LogLevel>
class check_by_tolerance : public OutputIf<LogLevel, -1, LogLevel>
{
public:
  template <class F>
    requires StringFunction<F>
  check_by_tolerance(
    const MathSize epsilon,
    const MathSize lhs,
    const MathSize rhs,
    const F& get_name
  ) noexcept
    : OutputIf<LogLevel, -1, LogLevel>(abs(lhs - rhs) >= epsilon, [&]() {
        return std::format(
          "Difference too big for {:s}: ({:g} > {:g}) for {:g} vs {:g}",
          get_name(),
          lhs - rhs,
          epsilon,
          rhs,
          lhs
        );
      })
  { }
  check_by_tolerance(
    const MathSize epsilon,
    const MathSize lhs,
    const MathSize rhs,
    const char* name
  ) noexcept
    : check_by_tolerance(epsilon, lhs, rhs, [&]() -> string { return name; })
  { }
};
using check_tolerance = check_by_tolerance<logging::level::fatal>;
using compare_tolerance = check_by_tolerance<logging::level::error>;
}   // namespace fs::logging
#endif
