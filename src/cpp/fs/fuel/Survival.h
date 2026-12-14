/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef FS_SURVIVAL_H
#define FS_SURVIVAL_H
#include "../stdafx.h"
#include "../grid/Cell.h"
#include "../probability/Thresholds.h"
#include "../wx/FireWeather.h"
#include "../wx/FwiWeather.h"
#include "Duff.h"
namespace fs::survival
{
// amount of duff to apply ffmc moisture to (cm) (1.2 cm is from Kerry's paper)
static constexpr MathSize DUFF_FFMC_DEPTH = 1.2;
/**
 * \brief Calculate probability of burning [Anderson eq 1]
 * \param mc_fraction moisture content (% / 100)
 * \return Calculate probability of burning [Anderson eq 1]
 */
[[nodiscard]] ThresholdSize probability_peat(
  const MathSize bulk_density,
  const MathSize inorganic_percent,
  const MathSize mc_fraction
) noexcept;
/**
 * \brief Survival probability calculated using probability of ony survival based on multiple
 * formulae
 * \param wx FwiWeather to calculate survival probability for
 * \return Chance of survival (% / 100)
 */
[[nodiscard]] ThresholdSize probability_by_moisture(
  const MathSize bulk_density,
  const MathSize inorganic_percent,
  const duff::Duff& duff_ffmc_type,
  const duff::Duff& duff_dmc_type,
  const MathSize dmc_ratio,
  const FwiWeather& wx
) noexcept;
class Survival
{
public:
  Survival() noexcept = delete;
  Survival(const ptr<const FireWeather> weather_);
  /**
   * \brief Whether or not the fire survives the conditions
   * \param time Time to use weather from
   * \param cell Cell to use
   * \param time_at_location How long the fire has been in that Cell
   * \return Whether or not the fire survives the conditions
   */
  [[nodiscard]] bool survives(
    const probability::Thresholds& extinction_thresholds,
    const DurationSize time,
    const Cell& cell,
    const DurationSize time_at_location
  ) const;
  using SurvivalMap = array<vector<float>, NUMBER_OF_FUELS>;

private:
  ThresholdSize survival_probability(const DurationSize time, const FuelCodeSize& in_fuel) const;
  ptr<const FireWeather> weather_{nullptr};
  SurvivalMap survival_probability_;
};
}   // namespace fs::survival
#endif
