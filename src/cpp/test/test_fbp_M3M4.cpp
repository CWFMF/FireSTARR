/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "common/test.h"
#include "fbp/common.h"
#include "FBPOld.h"
namespace fs::testing
{
int test_fbp()
{
  std::vector<std::future<int>> results{};
  // HACK: keep i in here so we don't need to add it incrementing to all calls
  size_t i = 0;
  auto add_test = [&](const auto& fct, auto... args) {
    // HACK: increment i in here so we don't need to add it incrementing to all calls
    results.push_back(std::move(std::async(launch::async, fct, args...)));
    ++i;
  };
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<0>>, "M3_M4_00");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<5>>, "M3_M4_05");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<10>>, "M3_M4_10");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<15>>, "M3_M4_15");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<20>>, "M3_M4_20");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<25>>, "M3_M4_25");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<30>>, "M3_M4_30");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<35>>, "M3_M4_35");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<40>>, "M3_M4_40");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<45>>, "M3_M4_45");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<50>>, "M3_M4_50");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<55>>, "M3_M4_55");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<60>>, "M3_M4_60");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<65>>, "M3_M4_65");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<70>>, "M3_M4_70");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<75>>, "M3_M4_75");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<80>>, "M3_M4_80");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<85>>, "M3_M4_85");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<90>>, "M3_M4_90");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<95>>, "M3_M4_95");
  add_test(&compare_fuel_variable_by_name<FuelOldM3M4<100>>, "M3_M4_100");
  int return_value{0};
  const auto n = results.size();
  for (size_t i = 0; i < n; ++i)
  {
    const auto pct = (100.0 * static_cast<MathSize>(i)) / static_cast<MathSize>(n);
    logging::verbose("{:05d} / {:05d} ({:03.1f}%)", i, n, pct);
    auto& result = results[i];
    if (auto cmp = result.get(); 0 == return_value && 0 != cmp)
    {
      // HACK: keep first value to return but need to wait for every future
      return_value = cmp;
    }
  }
  return return_value;
}
}   // namespace fs::testing
int main(const int argc, const char* const argv[]) { exit(call_main(argc, argv, test_fbp)); }
