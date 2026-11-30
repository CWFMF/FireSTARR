/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef FS_THRESHOLDS_H
#define FS_THRESHOLDS_H
#include "../stdafx.h"
#include "rng.h"
namespace fs::probability
{
class Thresholds
{
public:
  Thresholds() noexcept = default;
  auto clear() noexcept { probabilities_.clear(); }
  void make_threshold(
    mt19937_64* mt,
    const Day start_day,
    const Day last_date,
    ThresholdSize (*convert)(ThresholdSize value) = same
  );
  // Threshold for given time
  [[nodiscard]] ThresholdSize at(const DurationSize time) const;
  [[nodiscard]] const vector<ThresholdSize>& probabilities() { return probabilities_; }

private:
  // First day of simulation
  Day start_day_{};
  // Last day of simulation
  Day last_date_{};
  vector<ThresholdSize> probabilities_{};
};
}
#endif
