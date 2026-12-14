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
  add_test(&compare_fuel_by_name<FuelOldM4<5>>, "M4_05");
  add_test(&compare_fuel_by_name<FuelOldM4<10>>, "M4_10");
  add_test(&compare_fuel_by_name<FuelOldM4<15>>, "M4_15");
  add_test(&compare_fuel_by_name<FuelOldM4<20>>, "M4_20");
  add_test(&compare_fuel_by_name<FuelOldM4<25>>, "M4_25");
  add_test(&compare_fuel_by_name<FuelOldM4<30>>, "M4_30");
  add_test(&compare_fuel_by_name<FuelOldM4<35>>, "M4_35");
  add_test(&compare_fuel_by_name<FuelOldM4<40>>, "M4_40");
  add_test(&compare_fuel_by_name<FuelOldM4<45>>, "M4_45");
  add_test(&compare_fuel_by_name<FuelOldM4<50>>, "M4_50");
  add_test(&compare_fuel_by_name<FuelOldM4<55>>, "M4_55");
  add_test(&compare_fuel_by_name<FuelOldM4<60>>, "M4_60");
  add_test(&compare_fuel_by_name<FuelOldM4<65>>, "M4_65");
  add_test(&compare_fuel_by_name<FuelOldM4<70>>, "M4_70");
  add_test(&compare_fuel_by_name<FuelOldM4<75>>, "M4_75");
  add_test(&compare_fuel_by_name<FuelOldM4<80>>, "M4_80");
  add_test(&compare_fuel_by_name<FuelOldM4<85>>, "M4_85");
  add_test(&compare_fuel_by_name<FuelOldM4<90>>, "M4_90");
  add_test(&compare_fuel_by_name<FuelOldM4<95>>, "M4_95");
  add_test(&compare_fuel_by_name<FuelOldM4<100>>, "M4_100");
  add_test(&compare_fuel_by_name<FuelOldM4<0>>, "M4_00");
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
