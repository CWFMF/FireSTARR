/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "common/test.h"
#include "fbp/common.h"
#include "FBPOld.h"
int main(const int argc, const char* const argv[])
{
  exit(call_main(argc, argv, []() {
    return compare_fuel_variable_by_name_options<FuelOldO1>("O1", fuel_compare_grass());
  }));
}
