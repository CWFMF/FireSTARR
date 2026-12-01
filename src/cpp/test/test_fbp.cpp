/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "../fs/log/Log.h"
#include "../fs/sim/ArgumentParser.h"
#include "test_fbp/common.h"
int main(const int argc, const char* const argv[])
{
  setfperrors();
  using namespace fs::settings;
  using namespace fs::testing;
  constexpr auto fct_main = fs::testing::test_fbp;
  static const Usage USAGE_TEST{"Run tests and exit", ""};
  SettingsArgumentParser parser{USAGE_TEST, argc, argv, PositionalArgumentsRequired::NotRequired};
  parser.parse_args();
  const auto result = fct_main(argc, argv);
  fs::logging::note("Completed all tests and got code {}", result);
  exit(result);
}
