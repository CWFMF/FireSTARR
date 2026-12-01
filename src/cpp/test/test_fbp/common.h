/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef FS_TEST_COMMON_H
#define FS_TEST_COMMON_H
#include "../../fs/stdafx.h"
#include <compare>
#include "../../fs/data/RangeIterator.h"
#include "../../fs/fuel/FireBehaviourPrediction.h"
#include "../../fs/fuel/FuelLookup.h"
#include "../../fs/fuel/FuelType.h"
#include "../../fs/log/Log.h"
#include "../../fs/spread/FireSpread.h"
#include "../common/test.h"
#include "FuelOldLookup.h"
namespace fs::testing
{
// FIX: this was used to compare t
// o the old template version, but doesn't work now
//      left for reference for now so idea could be used for more tests
using fs::fuel::FuelType;
using fs::fuel::ROSOffset;
using fs::fuelold::FuelOldLookup;
using namespace fs::fuelold;
using fs::fuel::FuelLookup;
using fs::fuel::FuelType;
using fs::fuel::FuelVariable;
using fs::fuel::ROSOffset;
using fs::fuel::StandardFuel;
// check %, so 1 decimal is fine
static constexpr auto EPSILON = static_cast<MathSize>(1e-1);
std::tuple<const FuelType*, const FuelType*, const FuelType*, const FuelType*> by_name_i(
  const size_t i,
  const string name
);
int do_compare_values(const auto& lhs, const auto& rhs, const char* name);
int cmp(int& lhs, int rhs);
int cmp(int& lhs, const std::partial_ordering& rhs);
int cmp(int& r, const auto& lhs, const auto& rhs, const char* name);
template <typename... Args>
int cmp_tolerance(int& lhs, Args... args)
{
  // FIX: these comparisons should all be exactly equivalent
  static constexpr auto epsilon_nearly_equal = 1E-12;
  return cmp(lhs, logging::compare_tolerance(epsilon_nearly_equal, args...));
}
template <typename... Args>
int cmp_range(int& lhs, Args... args)
{
  return cmp(lhs, compare_range(args...));
}
int compare_fuel_valid(
  const string name,
  const FuelType* f_a,
  const FuelType* f_b,
  const char* msg = ""
);
// use vectors so FuelCompareOptions can assign any of these directly
static const auto BUI_RANGE_DEFAULTS = range(0.0, 300.0, 13.0);
static const auto DC_RANGE_DEFAULTS = range(0.0, 1000.0, 13.0);
static const vector<MathSize> DC_VALUES_GRASS{0, 10, 50, 100, 400, 499, 500, 501, 1000};
static const auto RANGE_MC_FRACTION = range(-1, 3, 0.011);
static const auto RANGE_WIND_SPEED = range(0, 200, 0.07);
static const auto RANGE_BUI_EFFECT = range(-1, 300, 0.7);
static const auto RANGE_CFB = range(0, 100, 0.03);
static const auto RANGE_ISI = range(0, 250, 0.3);
struct FuelCompareOptions
{
  // HACK: can't figure out how to refer to a range so just use vectors
  // single values for defaults
  const vector<int> nd_values{80};
  const vector<MathSize> bui_values{60};
  const vector<MathSize> dc_values{200};
};
static const FuelCompareOptions FUEL_COMPARE_DEFAULT{};
static const FuelCompareOptions FUEL_COMPARE_DECIDUOUS{.bui_values = BUI_RANGE_DEFAULTS};
int compare_spread(
  const string name,
  const FuelType* a,
  const FuelType* b,
  const FuelCompareOptions options = FUEL_COMPARE_DEFAULT
);
int compare_fuel_basic(
  const string name,
  const FuelType* f_a,
  const FuelType* f_b,
  const FuelCompareOptions options = FUEL_COMPARE_DEFAULT
);
template <class TypeB>
auto compare_fuel(
  const string name,
  const FuelType* f_a,
  const FuelType* f_b,
  const FuelCompareOptions options = FUEL_COMPARE_DEFAULT
)
{
  using TypeA = StandardFuel;
  // so we don't need dynamic_cast in call
  const TypeA& a = *dynamic_cast<const TypeA*>(f_a);
  const TypeB& b = *dynamic_cast<const TypeB*>(f_b);
  int r{0};
  cmp(r, compare_fuel_basic(name, f_a, f_b, options));
  //
  // FuelBase
  //
  cmp(r, a.bulkDensity(), b.bulkDensity(), "bulkDensity");
  cmp(r, a.inorganicPercent(), b.inorganicPercent(), "inorganicPercent");
  cmp(r, a.duffDepth(), b.duffDepth(), "duffDepth");
  cmp(
    r,
    testing::compare_duff("duffDmcType", *a.duffDmcType(), *b.duffDmcType(), logging::level::debug)
  );
  cmp(
    r,
    testing::compare_duff(
      "duffFfmcType", *a.duffFfmcType(), *b.duffFfmcType(), logging::level::debug
    )
  );
  cmp(r, a.ffmcRatio(), b.ffmcRatio(), "ffmcRatio");
  cmp(r, a.dmcRatio(), b.dmcRatio(), "dmcRatio");
  //
  // StandardFuel
  //
  cmp_range(
    r,
    "rosBasic()",
    "isi",
    [=, &a](const auto& v) { return a.rosBasic(v); },
    [=, &b](const auto& v) { return b.rosBasic(v); },
    EPSILON,
    RANGE_ISI
  );
  // MathSize limitIsf(const MathSize mu, const MathSize rsf) const noexcept
  cmp(r, a.bui0(), b.bui0(), "bui0");
  cmp(r, a.a(), b.a(), "a");
  cmp(r, a.negB(), b.negB(), "negB");
  cmp(r, a.c(), b.c(), "c");
  // fmc) noexcept
  cmp(r, a.logQ(), b.logQ(), "logQ");
  return r;
}
template <class TypeB>
auto compare_fuel_variable(
  const string name,
  const FuelType* f_a,
  const FuelType* f_b,
  const FuelCompareOptions options = FUEL_COMPARE_DEFAULT
)
{
  using TypeA = FuelVariable;
  // so we don't need dynamic_cast in call
  const TypeA& a = *dynamic_cast<const TypeA*>(f_a);
  const TypeB& b = *dynamic_cast<const TypeB*>(f_b);
  assert(a.summer() != a.spring());
  // FIX: calling functions of FuelVariable should throw, but don't bother checking that
  if (const auto cmp = compare_fuel_basic(name, f_a->summer(), f_b->summer(), options); 0 != cmp)
  {
    return cmp;
  }
  return compare_fuel_basic(name, a.spring(), b.spring(), options);
}
// static constexpr FuelCompareOptions FUEL_COMPARE_DECIDUOUS{.dc_values = DC_DEFAULT_SINGLE};
vector<int> find_nd_values();
template <class TypeB>
auto compare_fuel_by_index(const size_t i, const string name)
{
  auto [f_a, f_b, a, b] = by_name_i(i, name);
  return compare_fuel<TypeB>(name, f_a, f_b);
}
template <class TypeB>
auto compare_fuel_variable_by_index(const size_t i, const string name)
{
  auto [f_a, f_b, a, b] = by_name_i(i, name);
  return compare_fuel_variable<TypeB>(name, f_a, f_b);
}
template <class TypeB>
auto compare_fuel_by_index_options(
  const size_t i,
  const string name,
  const FuelCompareOptions options
)
{
  // HACK: can't get reference properly when options has default value
  auto [f_a, f_b, a, b] = by_name_i(i, name);
  return compare_fuel<TypeB>(name, f_a, f_b, options);
}
template <class TypeB>
auto compare_fuel_variable_by_index_options(
  const size_t i,
  const string name,
  const FuelCompareOptions options
)
{
  // HACK: can't get reference properly when options has default value
  auto [f_a, f_b, a, b] = by_name_i(i, name);
  return compare_fuel_variable<TypeB>(name, f_a, f_b, options);
}
int compare_fuel_valid_by_index(const size_t i, const string name, const char* msg = "");
int test_fbp();
}
#endif
