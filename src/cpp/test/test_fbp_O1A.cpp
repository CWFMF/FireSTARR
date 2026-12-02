/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "common/test.h"
#include "fbp/common.h"
#include "FBPOld.h"
int main(const int argc, const char* const argv[])
{
  exit(call_main(argc, argv, []() {
    return compare_fuel_by_name_options<FuelOldO1A>("O1_A", fuel_compare_grass());
  }));
}
