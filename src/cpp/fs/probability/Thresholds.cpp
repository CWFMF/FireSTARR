/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "Thresholds.h"
#include "../sim/Settings.h"
#include "../util/TimeUtil.h"
#include "rng.h"
namespace fs::probability
{
void Thresholds::make_threshold(
  mt19937_64* mt,
  const Day start_day,
  const Day last_date,
  ThresholdSize (*convert)(ThresholdSize value)
)
{
  start_day_ = start_day;
  last_date_ = last_date;
  // HACK: resolve once and fail if not set already
  static const auto& settings = fs::settings::instance();
  // track this here because reset is always called before use
  // HACK: +2 so there's something there if we land exactly on the end date
  const auto num = (static_cast<size_t>(last_date) - start_day + 2) * DAY_HOURS;
  clear();
  probabilities_.resize(num);
  if (nullptr != mt)
  {
    probability::make_threshold(
      &probabilities_,
      mt,
      start_day,
      last_date,
      settings.threshold_scenario_weight,
      settings.threshold_daily_weight,
      settings.threshold_hourly_weight,
      convert
    );
  }
}
[[nodiscard]] ThresholdSize Thresholds::at(const DurationSize time) const
{
  const auto t = time_index(time - start_day_);
  if (probabilities_.size() <= t)
  {
    // always survive if out of weather range
    return 0.0;
  }
  return probabilities_.at(t);
}
}   // namespace fs::probability
