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
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<5>>, "M1_M2_05");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<10>>, "M1_M2_10");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<15>>, "M1_M2_15");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<20>>, "M1_M2_20");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<25>>, "M1_M2_25");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<30>>, "M1_M2_30");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<35>>, "M1_M2_35");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<40>>, "M1_M2_40");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<45>>, "M1_M2_45");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<50>>, "M1_M2_50");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<55>>, "M1_M2_55");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<60>>, "M1_M2_60");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<65>>, "M1_M2_65");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<70>>, "M1_M2_70");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<75>>, "M1_M2_75");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<80>>, "M1_M2_80");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<85>>, "M1_M2_85");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<90>>, "M1_M2_90");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<95>>, "M1_M2_95");
  add_test(&compare_fuel_variable_by_name<FuelOldM1M2<0>>, "M1_M2_00");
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
