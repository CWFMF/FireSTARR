/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "common/test.h"
#include "test_fbp/common.h"
#include "FBPOld.h"
namespace fs::testing
{
int test_fbp(const int argc, const char* const argv[])
{
  std::ignore = argc;
  std::ignore = argv;
  static auto nd_all_values = find_nd_values();
  logging::info("Testing FBP");
  // HACK: initialize here so nd_all_values is set
  static const FuelCompareOptions FUEL_COMPARE_GRASS{
    .nd_values = nd_all_values, .dc_values = DC_VALUES_GRASS
  };
  // for (size_t i = 0; i < FuelOldLookup::Fuels.size(); ++i)
  // {
  //   auto& a = *fuel::Fuels[i];
  //   auto& b = *dynamic_cast<fs::FuelBase*>(FuelOldLookup::Fuels[i]);
  //   compare(a.name(), a, b);
  //   // compare("", *fuel::Fuels[i], *FuelOldLookup::Fuels[i]);
  // }
  std::vector<std::future<int>> results{};
  // HACK: keep i in here so we don't need to add it incrementing to all calls
  size_t i = 0;
  auto add_test = [&](const auto& fct, auto... args) {
    // HACK: increment i in here so we don't need to add it incrementing to all calls
    results.push_back(std::move(std::async(launch::async, fct, i++, args...)));
  };
  add_test(&compare_fuel_valid_by_index, "Non-fuel", "basic test only");
  add_test(&compare_fuel_valid_by_index, "Invalid", "basic test only");
  add_test(&compare_fuel_by_index<FuelOldC1>, "C1");
  add_test(&compare_fuel_by_index<FuelOldC2>, "C2");
  add_test(&compare_fuel_by_index<FuelOldC3>, "C3");
  add_test(&compare_fuel_by_index<FuelOldC4>, "C4");
  add_test(&compare_fuel_by_index<FuelOldC5>, "C5");
  add_test(&compare_fuel_by_index<FuelOldC6>, "C6");
  add_test(&compare_fuel_by_index<FuelOldC7>, "C7");
  add_test(&compare_fuel_by_index_options<FuelOldD1>, "D1", FUEL_COMPARE_DECIDUOUS);
  add_test(&compare_fuel_by_index_options<FuelOldD2>, "D2", FUEL_COMPARE_DECIDUOUS);
  add_test(&compare_fuel_by_index_options<FuelOldO1A>, "O1_A", FUEL_COMPARE_GRASS);
  add_test(&compare_fuel_by_index_options<FuelOldO1B>, "O1_B", FUEL_COMPARE_GRASS);
  add_test(&compare_fuel_by_index<FuelOldS1>, "S1");
  add_test(&compare_fuel_by_index<FuelOldS2>, "S2");
  add_test(&compare_fuel_by_index<FuelOldS3>, "S3");
  add_test(&compare_fuel_variable_by_index_options<FuelOldD1D2>, "D1_D2", FUEL_COMPARE_DECIDUOUS);
  add_test(&compare_fuel_by_index<FuelOldM1<5>>, "M1_05");
  add_test(&compare_fuel_by_index<FuelOldM1<10>>, "M1_10");
  add_test(&compare_fuel_by_index<FuelOldM1<15>>, "M1_15");
  add_test(&compare_fuel_by_index<FuelOldM1<20>>, "M1_20");
  add_test(&compare_fuel_by_index<FuelOldM1<25>>, "M1_25");
  add_test(&compare_fuel_by_index<FuelOldM1<30>>, "M1_30");
  add_test(&compare_fuel_by_index<FuelOldM1<35>>, "M1_35");
  add_test(&compare_fuel_by_index<FuelOldM1<40>>, "M1_40");
  add_test(&compare_fuel_by_index<FuelOldM1<45>>, "M1_45");
  add_test(&compare_fuel_by_index<FuelOldM1<50>>, "M1_50");
  add_test(&compare_fuel_by_index<FuelOldM1<55>>, "M1_55");
  add_test(&compare_fuel_by_index<FuelOldM1<60>>, "M1_60");
  add_test(&compare_fuel_by_index<FuelOldM1<65>>, "M1_65");
  add_test(&compare_fuel_by_index<FuelOldM1<70>>, "M1_70");
  add_test(&compare_fuel_by_index<FuelOldM1<75>>, "M1_75");
  add_test(&compare_fuel_by_index<FuelOldM1<80>>, "M1_80");
  add_test(&compare_fuel_by_index<FuelOldM1<85>>, "M1_85");
  add_test(&compare_fuel_by_index<FuelOldM1<90>>, "M1_90");
  add_test(&compare_fuel_by_index<FuelOldM1<95>>, "M1_95");
  add_test(&compare_fuel_by_index<FuelOldM2<5>>, "M2_05");
  add_test(&compare_fuel_by_index<FuelOldM2<10>>, "M2_10");
  add_test(&compare_fuel_by_index<FuelOldM2<15>>, "M2_15");
  add_test(&compare_fuel_by_index<FuelOldM2<20>>, "M2_20");
  add_test(&compare_fuel_by_index<FuelOldM2<25>>, "M2_25");
  add_test(&compare_fuel_by_index<FuelOldM2<30>>, "M2_30");
  add_test(&compare_fuel_by_index<FuelOldM2<35>>, "M2_35");
  add_test(&compare_fuel_by_index<FuelOldM2<40>>, "M2_40");
  add_test(&compare_fuel_by_index<FuelOldM2<45>>, "M2_45");
  add_test(&compare_fuel_by_index<FuelOldM2<50>>, "M2_50");
  add_test(&compare_fuel_by_index<FuelOldM2<55>>, "M2_55");
  add_test(&compare_fuel_by_index<FuelOldM2<60>>, "M2_60");
  add_test(&compare_fuel_by_index<FuelOldM2<65>>, "M2_65");
  add_test(&compare_fuel_by_index<FuelOldM2<70>>, "M2_70");
  add_test(&compare_fuel_by_index<FuelOldM2<75>>, "M2_75");
  add_test(&compare_fuel_by_index<FuelOldM2<80>>, "M2_80");
  add_test(&compare_fuel_by_index<FuelOldM2<85>>, "M2_85");
  add_test(&compare_fuel_by_index<FuelOldM2<90>>, "M2_90");
  add_test(&compare_fuel_by_index<FuelOldM2<95>>, "M2_95");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<5>>, "M1_M2_05");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<10>>, "M1_M2_10");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<15>>, "M1_M2_15");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<20>>, "M1_M2_20");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<25>>, "M1_M2_25");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<30>>, "M1_M2_30");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<35>>, "M1_M2_35");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<40>>, "M1_M2_40");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<45>>, "M1_M2_45");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<50>>, "M1_M2_50");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<55>>, "M1_M2_55");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<60>>, "M1_M2_60");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<65>>, "M1_M2_65");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<70>>, "M1_M2_70");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<75>>, "M1_M2_75");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<80>>, "M1_M2_80");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<85>>, "M1_M2_85");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<90>>, "M1_M2_90");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<95>>, "M1_M2_95");
  add_test(&compare_fuel_by_index<FuelOldM3<5>>, "M3_05");
  add_test(&compare_fuel_by_index<FuelOldM3<10>>, "M3_10");
  add_test(&compare_fuel_by_index<FuelOldM3<15>>, "M3_15");
  add_test(&compare_fuel_by_index<FuelOldM3<20>>, "M3_20");
  add_test(&compare_fuel_by_index<FuelOldM3<25>>, "M3_25");
  add_test(&compare_fuel_by_index<FuelOldM3<30>>, "M3_30");
  add_test(&compare_fuel_by_index<FuelOldM3<35>>, "M3_35");
  add_test(&compare_fuel_by_index<FuelOldM3<40>>, "M3_40");
  add_test(&compare_fuel_by_index<FuelOldM3<45>>, "M3_45");
  add_test(&compare_fuel_by_index<FuelOldM3<50>>, "M3_50");
  add_test(&compare_fuel_by_index<FuelOldM3<55>>, "M3_55");
  add_test(&compare_fuel_by_index<FuelOldM3<60>>, "M3_60");
  add_test(&compare_fuel_by_index<FuelOldM3<65>>, "M3_65");
  add_test(&compare_fuel_by_index<FuelOldM3<70>>, "M3_70");
  add_test(&compare_fuel_by_index<FuelOldM3<75>>, "M3_75");
  add_test(&compare_fuel_by_index<FuelOldM3<80>>, "M3_80");
  add_test(&compare_fuel_by_index<FuelOldM3<85>>, "M3_85");
  add_test(&compare_fuel_by_index<FuelOldM3<90>>, "M3_90");
  add_test(&compare_fuel_by_index<FuelOldM3<95>>, "M3_95");
  add_test(&compare_fuel_by_index<FuelOldM3<100>>, "M3_100");
  add_test(&compare_fuel_by_index<FuelOldM4<5>>, "M4_05");
  add_test(&compare_fuel_by_index<FuelOldM4<10>>, "M4_10");
  add_test(&compare_fuel_by_index<FuelOldM4<15>>, "M4_15");
  add_test(&compare_fuel_by_index<FuelOldM4<20>>, "M4_20");
  add_test(&compare_fuel_by_index<FuelOldM4<25>>, "M4_25");
  add_test(&compare_fuel_by_index<FuelOldM4<30>>, "M4_30");
  add_test(&compare_fuel_by_index<FuelOldM4<35>>, "M4_35");
  add_test(&compare_fuel_by_index<FuelOldM4<40>>, "M4_40");
  add_test(&compare_fuel_by_index<FuelOldM4<45>>, "M4_45");
  add_test(&compare_fuel_by_index<FuelOldM4<50>>, "M4_50");
  add_test(&compare_fuel_by_index<FuelOldM4<55>>, "M4_55");
  add_test(&compare_fuel_by_index<FuelOldM4<60>>, "M4_60");
  add_test(&compare_fuel_by_index<FuelOldM4<65>>, "M4_65");
  add_test(&compare_fuel_by_index<FuelOldM4<70>>, "M4_70");
  add_test(&compare_fuel_by_index<FuelOldM4<75>>, "M4_75");
  add_test(&compare_fuel_by_index<FuelOldM4<80>>, "M4_80");
  add_test(&compare_fuel_by_index<FuelOldM4<85>>, "M4_85");
  add_test(&compare_fuel_by_index<FuelOldM4<90>>, "M4_90");
  add_test(&compare_fuel_by_index<FuelOldM4<95>>, "M4_95");
  add_test(&compare_fuel_by_index<FuelOldM4<100>>, "M4_100");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<0>>, "M3_M4_00");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<5>>, "M3_M4_05");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<10>>, "M3_M4_10");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<15>>, "M3_M4_15");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<20>>, "M3_M4_20");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<25>>, "M3_M4_25");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<30>>, "M3_M4_30");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<35>>, "M3_M4_35");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<40>>, "M3_M4_40");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<45>>, "M3_M4_45");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<50>>, "M3_M4_50");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<55>>, "M3_M4_55");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<60>>, "M3_M4_60");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<65>>, "M3_M4_65");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<70>>, "M3_M4_70");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<75>>, "M3_M4_75");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<80>>, "M3_M4_80");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<85>>, "M3_M4_85");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<90>>, "M3_M4_90");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<95>>, "M3_M4_95");
  add_test(&compare_fuel_by_index<FuelOldM1<0>>, "M1_00");
  add_test(&compare_fuel_by_index<FuelOldM2<0>>, "M2_00");
  add_test(&compare_fuel_variable_by_index<FuelOldM1M2<0>>, "M1_M2_00");
  add_test(&compare_fuel_by_index<FuelOldM3<0>>, "M3_00");
  add_test(&compare_fuel_by_index<FuelOldM4<0>>, "M4_00");
  add_test(&compare_fuel_variable_by_index<FuelOldM3M4<100>>, "M3_M4_100");
  add_test(&compare_fuel_variable_by_index_options<FuelOldO1>, "O1", FUEL_COMPARE_GRASS);
  do_compare_values(NUMBER_OF_FUELS, i, "Number of fuels");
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
}
int main(const int argc, const char* const argv[]) { exit(call_main(test_fbp, argc, argv)); }
