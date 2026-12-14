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
  add_test(&compare_fuel_by_name<FuelOldM1<5>>, "M1_05");
  add_test(&compare_fuel_by_name<FuelOldM1<10>>, "M1_10");
  add_test(&compare_fuel_by_name<FuelOldM1<15>>, "M1_15");
  add_test(&compare_fuel_by_name<FuelOldM1<20>>, "M1_20");
  add_test(&compare_fuel_by_name<FuelOldM1<25>>, "M1_25");
  add_test(&compare_fuel_by_name<FuelOldM1<30>>, "M1_30");
  add_test(&compare_fuel_by_name<FuelOldM1<35>>, "M1_35");
  add_test(&compare_fuel_by_name<FuelOldM1<40>>, "M1_40");
  add_test(&compare_fuel_by_name<FuelOldM1<45>>, "M1_45");
  add_test(&compare_fuel_by_name<FuelOldM1<50>>, "M1_50");
  add_test(&compare_fuel_by_name<FuelOldM1<55>>, "M1_55");
  add_test(&compare_fuel_by_name<FuelOldM1<60>>, "M1_60");
  add_test(&compare_fuel_by_name<FuelOldM1<65>>, "M1_65");
  add_test(&compare_fuel_by_name<FuelOldM1<70>>, "M1_70");
  add_test(&compare_fuel_by_name<FuelOldM1<75>>, "M1_75");
  add_test(&compare_fuel_by_name<FuelOldM1<80>>, "M1_80");
  add_test(&compare_fuel_by_name<FuelOldM1<85>>, "M1_85");
  add_test(&compare_fuel_by_name<FuelOldM1<90>>, "M1_90");
  add_test(&compare_fuel_by_name<FuelOldM1<95>>, "M1_95");
  add_test(&compare_fuel_by_name<FuelOldM1<0>>, "M1_00");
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
