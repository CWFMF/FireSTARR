/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef FS_TEST_H
#define FS_TEST_H
#include <concepts>
#include <numeric>
#include "../../fs/log/Log.h"
#include "../../fs/sim/ArgumentParser.h"
#include "../../fs/sim/Settings.h"
#include "../../fs/unstable.h"
namespace fs::testing
{
inline int first_non_zero(const int a, const int b)
{
  // keep first non-zero value
  return 0 == a ? b : a;
}
template <class T>
int compare_range(
  const char* name_fct,
  const char* name_param,
  const auto fct_a,
  const auto fct_b,
  const MathSize epsilon,
  const T& it
)
{
  logging::debug("Checking {:s}", name_fct);
  // return first non-zero value
  return std::transform_reduce(
#if !defined(__APPLE__) || !defined(__clang__)
    // apple clang doesn't support this?
    std::execution::par_unseq,
#endif
    it.begin(),
    it.end(),
    0,
    first_non_zero,
    [&](const auto& v) {
      const auto msg = std::format("{} ({} = {})", name_fct, name_param, v);
      const auto r = logging::compare_tolerance(epsilon, fct_a(v), fct_b(v), msg.c_str());
      logging::verbose("{:s}", msg);
      return r;
    }
  );
}
template <logging::level LogLevel = logging::level::info, class TypeA, class TypeB>
int compare_duff(const string name, const TypeA& a, const TypeB& b)
{
  static constexpr int RESOLUTION = 10000;
  static constexpr MathSize RANGE = 250.0;
  // check %, so 1 decimal is fine
  static constexpr auto EPSILON = static_cast<MathSize>(1e-1);
  std::ignore = logging::output<LogLevel>("Checking {:s}", name);
  logging::check_equal_verbose<logging::level::debug>(as_value(a.ash), as_value(b.ash), "ash");
  logging::check_equal_verbose<logging::level::debug>(as_value(a.rho), as_value(b.rho), "rho");
  logging::check_equal_verbose<logging::level::debug>(as_value(a.b0), as_value(b.b0), "b0");
  logging::check_equal_verbose<logging::level::debug>(as_value(a.b1), as_value(b.b1), "b1");
  logging::check_equal_verbose<logging::level::debug>(as_value(a.b2), as_value(b.b2), "b2");
  logging::check_equal_verbose<logging::level::debug>(as_value(a.b3), as_value(b.b3), "b3");
  for (auto i = 0; i < RESOLUTION; ++i)
  {
    const MathSize mc = RANGE * i / RESOLUTION;
    const auto msg = std::format("probability of survival (mc = {})", mc);
    logging::check_tolerance(
      EPSILON, a.probabilityOfSurvival(mc), b.probabilityOfSurvival(mc), msg.c_str()
    );
  }
  return 0;
}
// // HACK: change order of template arguments so we can have a default
// template <class TypeA, class TypeB, logging::level LogLevel = logging::level::info>
// int compare_duff(const string name, const TypeA& a, const TypeB& b)
// {
//   compare_duff <
// }
// FIX: this was used to compare to the old template version, but now just
//      compares each Duff to itself
int test_duff();
// call all tests in the same manner
int call_main(const int argc, const char* const argv[], auto fct)
{
  setfperrors();
  using namespace fs::settings;
  static const Usage USAGE_TEST{"Run tests and exit", ""};
  SettingsArgumentParser parser{USAGE_TEST, argc, argv, PositionalArgumentsRequired::NotRequired};
  parser.parse_args();
  const int result = fct();
  fs::logging::note("Completed all tests and got code {}", result);
  return result;
}
}
using namespace fs::testing;
#endif
