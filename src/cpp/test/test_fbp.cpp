/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "common/test.h"
#include "fbp/common.h"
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
  add_test(&compare_fuel_valid_by_name, "Non-fuel", "basic test only");
  add_test(&compare_fuel_valid_by_name, "Invalid", "basic test only");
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
}   // namespace fs::testing
int main(const int argc, const char* const argv[]) { exit(call_main(argc, argv, test_fbp)); }
