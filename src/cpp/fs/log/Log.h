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
template <typename T>
concept StringFunction = requires(const T& t) {
  { t() } -> std::convertible_to<string>;
};
// use [[nodiscard]] so we notice if output is used directly somewhere
// since we're not checking log level at this point the message can be resolved to a string
void output_no_check(logging::level log_level, const string msg) DEBUG_NOEXCEPT_OFF;
// HACK: if this is a class then we can subclass it for different things
template <
  logging::level LogLevel,
  int DefaultCompareValue = 0,
  bool Verbose = false,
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
  // OutputIf functions
  template <class F, typename... Args>
    requires StringFunction<F>
  Output(
    const F& get_name,
    const int cmp,
    std::format_string<Args...> format,
    Args... args
  ) noexcept
    : Output(cmp, format, std::forward<Args>(args)...)
  {
    if constexpr (Verbose)
    {
      Output<LogLevel>("{:s} matches", get_name());
    }
  }
  Output(const bool lhs, const bool rhs, const char* name) noexcept
    : Output(
        [&]() -> string { return name; },
        cmp_as_int(lhs, rhs),
        "Expected {:s} to be {:s} but got {:s}",
        name,
        bool_as_char(lhs),
        bool_as_char(rhs)
      )
  { }
  Output(const char* lhs, const char* rhs, const char* name) noexcept
    : Output(
        [&]() -> string { return name; },
        strcmp(lhs, rhs),
        "Expected {:s} to be {:s} got {:s}",
        name,
        rhs,
        lhs
      )
  { }
  template <typename T>
  Output(const T lhs, const T rhs, const char* name) noexcept
    : Output(
        [&]() -> string { return name; },
        cmp_as_int(lhs, rhs),
        "Expected {:s} to be {} but got {}",
        name,
        rhs,
        lhs
      )
  { }
  template <class T>
    requires HasValue<T>
  Output(const T lhs, const T rhs, const char* name) DEBUG_NOEXCEPT_OFF
    : Output(as_value(lhs), as_value(rhs), name)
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
using check_fatal = Output<logging::level::fatal, -1>;
using check_equal = Output<logging::level::fatal, -1>;
using compare_equal = Output<logging::level::error, -1>;
template <logging::level LogLevel>
using check_equal_verbose = Output<LogLevel, -1, true, logging::level::fatal>;
template <logging::level LogLevel>
using compare_equal_verbose = Output<LogLevel, -1, true, logging::level::error>;
template <logging::level LogLevel>
class check_by_tolerance : public Output<LogLevel, -1, false, LogLevel>
{
public:
  template <class F>
    requires StringFunction<F>
  check_by_tolerance(
    const F& get_name,
    const MathSize epsilon,
    const MathSize lhs,
    const MathSize rhs
  ) noexcept
    : Output<LogLevel, -1, false, LogLevel>(
        [&]() {
          return std::format(
            "Difference too big for {:s}: ({:g} > {:g}) for {:g} vs {:g}",
            get_name(),
            lhs - rhs,
            epsilon,
            rhs,
            lhs
          );
        },
        abs(lhs - rhs) >= epsilon
      )
  { }
  check_by_tolerance(
    const MathSize epsilon,
    const MathSize lhs,
    const MathSize rhs,
    const char* name
  ) noexcept
    : check_by_tolerance([&]() -> string { return name; }, epsilon, lhs, rhs)
  { }
};
using check_tolerance = check_by_tolerance<logging::level::fatal>;
using compare_tolerance = check_by_tolerance<logging::level::error>;
}
#endif
