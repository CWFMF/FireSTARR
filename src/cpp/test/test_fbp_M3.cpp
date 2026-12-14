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
  add_test(&compare_fuel_by_name<FuelOldM3<5>>, "M3_05");
  add_test(&compare_fuel_by_name<FuelOldM3<10>>, "M3_10");
  add_test(&compare_fuel_by_name<FuelOldM3<15>>, "M3_15");
  add_test(&compare_fuel_by_name<FuelOldM3<20>>, "M3_20");
  add_test(&compare_fuel_by_name<FuelOldM3<25>>, "M3_25");
  add_test(&compare_fuel_by_name<FuelOldM3<30>>, "M3_30");
  add_test(&compare_fuel_by_name<FuelOldM3<35>>, "M3_35");
  add_test(&compare_fuel_by_name<FuelOldM3<40>>, "M3_40");
  add_test(&compare_fuel_by_name<FuelOldM3<45>>, "M3_45");
  add_test(&compare_fuel_by_name<FuelOldM3<50>>, "M3_50");
  add_test(&compare_fuel_by_name<FuelOldM3<55>>, "M3_55");
  add_test(&compare_fuel_by_name<FuelOldM3<60>>, "M3_60");
  add_test(&compare_fuel_by_name<FuelOldM3<65>>, "M3_65");
  add_test(&compare_fuel_by_name<FuelOldM3<70>>, "M3_70");
  add_test(&compare_fuel_by_name<FuelOldM3<75>>, "M3_75");
  add_test(&compare_fuel_by_name<FuelOldM3<80>>, "M3_80");
  add_test(&compare_fuel_by_name<FuelOldM3<85>>, "M3_85");
  add_test(&compare_fuel_by_name<FuelOldM3<90>>, "M3_90");
  add_test(&compare_fuel_by_name<FuelOldM3<95>>, "M3_95");
  add_test(&compare_fuel_by_name<FuelOldM3<100>>, "M3_100");
  add_test(&compare_fuel_by_name<FuelOldM3<0>>, "M3_00");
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
