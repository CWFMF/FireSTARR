/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "Survival.h"
#include "../sim/Settings.h"
#include "../util/TimeUtil.h"
namespace fs::survival
{
ThresholdSize probability_peat(
  const MathSize bulk_density,
  const MathSize inorganic_percent,
  const MathSize mc_fraction
) noexcept
{
  // Anderson table 1
  const auto pb = bulk_density;
  // Anderson table 1
  const auto fi = inorganic_percent;
  const auto pi = fi * pb;
  // Inorganic ratio
  const auto ri = fi / (1 - fi);
  const auto const_part = -19.329 + 1.7170 * ri + 23.059 * pi;
  // Anderson eq 1
  return 1 / (1 + exp(17.047 * mc_fraction / (1 - fi) + const_part));
}
ThresholdSize probability_by_moisture(
  const MathSize bulk_density,
  const MathSize inorganic_percent,
  const duff::Duff& duff_ffmc_type,
  const duff::Duff& duff_dmc_type,
  const MathSize dmc_ratio,
  const FwiWeather& wx
) noexcept
{
  // divide by 100 since we need moisture ratio
  //    IFERROR(((1 / (1 + EXP($G$43 + $I$43 *
  //            (Q$44 * $O$43 + $N$43)))) -
  //            (1 / (1 + EXP($G$43 + $I$43 * (2.5 * $O$43 + $N$43)))))
  //            / (1 / (1 + EXP($G$43 + $I$43 * $N$43))), 0)
  // HACK: use same constants for all fuels because they seem to work nicer than
  // using the ratios, but they change anyway because of the other fuel attributes
  static const auto WFfmc = 0.25;
  static const auto WDmc = 1.0;
  static const auto RatioHartford = 0.5;
  static const auto RatioFrandsen = 1.0 - RatioHartford;
  static const auto RatioAspen = 0.5;
  static const auto RatioFuel = 1.0 - RatioAspen;
  const auto ffmc_ratio = 1 - dmc_ratio;
  const auto mc_ffmc = wx.mcFfmc() * WFfmc + WDmc;
  static const auto McFfmcSaturated = 2.5 * WFfmc + WDmc;
  static const auto McDmc = WDmc;
  const auto prob_ffmc_peat = probability_peat(bulk_density, inorganic_percent, mc_ffmc);
  const auto prob_ffmc_peat_saturated =
    probability_peat(bulk_density, inorganic_percent, McFfmcSaturated);
  const auto prob_ffmc_peat_zero = probability_peat(bulk_density, inorganic_percent, McDmc);
  const auto prob_ffmc_peat_weighted =
    (prob_ffmc_peat - prob_ffmc_peat_saturated) / prob_ffmc_peat_zero;
  const auto prob_ffmc = duff_ffmc_type.probabilityOfSurvival(mc_ffmc * 100);
  const auto prob_ffmc_saturated = duff_ffmc_type.probabilityOfSurvival(McFfmcSaturated * 100);
  const auto prob_ffmc_zero = duff_ffmc_type.probabilityOfSurvival(McDmc);
  const auto prob_ffmc_weighted = (prob_ffmc - prob_ffmc_saturated) / prob_ffmc_zero;
  const auto term_otway = exp(-3.11 + 0.12 * as_value(wx.dmc()));
  const auto prob_otway = term_otway / (1 + term_otway);
  const auto mc_pct = wx.mcDmcPct() * dmc_ratio + wx.mcFfmcPct() * ffmc_ratio;
  const auto prob_weight_ffmc = duff_ffmc_type.probabilityOfSurvival(mc_pct);
  const auto prob_weight_ffmc_peat =
    probability_peat(bulk_density, inorganic_percent, mc_pct / 100);
  const auto prob_weight_dmc = duff_dmc_type.probabilityOfSurvival(wx.mcDmcPct());
  const auto prob_weight_dmc_peat = probability_peat(bulk_density, inorganic_percent, wx.mcDmc());
  // chance of survival is 1 - chance of it not surviving in every fuel
  const auto tot_prob =
    1
    - (1 - prob_ffmc_peat_weighted) * (1 - prob_ffmc_weighted)
        * ((1 - prob_otway) * RatioAspen + ((1 - prob_weight_ffmc_peat) * RatioHartford + (1 - prob_weight_ffmc) * RatioFrandsen) * ((1 - prob_weight_dmc_peat) * RatioHartford + (1 - prob_weight_dmc) * RatioFrandsen) * RatioFuel);
  return tot_prob;
}
using SurvivalMap = Survival::SurvivalMap;
// use an array instead of a map since number of values is so small and access should be faster
SurvivalMap make_survival(const FireWeather& fire_wx)
{
  static const auto& settings = fs::settings::instance();
  static const auto& lookup = settings.fuel_lookup.lookup();
  const auto& used_fuels = lookup.usedFuels();
  const auto& weather_by_hour_by_day = fire_wx.getWeather();
  const auto min_date = fire_wx.minDate();
  const auto max_date = fire_wx.maxDate();
  SurvivalMap result{};
  for (const auto& in_fuel : used_fuels)
  {
    const auto code = FuelType::safeCode(in_fuel);
    if (nullptr != in_fuel && INVALID_FUEL_CODE != code)
    {
      auto by_fuel = vector<float>{};
      by_fuel.resize((static_cast<size_t>(max_date) - min_date + 2) * DAY_HOURS);
      // calculate the entire stream for this fuel
      for (auto day = min_date; day <= max_date; ++day)
      {
        for (auto h = 0; h < DAY_HOURS; ++h)
        {
          const auto wx = weather_by_hour_by_day.at(time_index(day, h, min_date));
          const auto i = time_index(day, h, min_date);
          by_fuel.at(i) =
            static_cast<float>(wx.isNull() ? 0.0 : (in_fuel->survivalProbability(wx)));
        }
      }
      result.at(code) = std::move(by_fuel);
    }
  }
  return result;
}
Survival::Survival(const ptr<const FireWeather> fire_wx)
  : weather_{fire_wx}, survival_probability_{make_survival(*fire_wx)}
{ }
ThresholdSize Survival::survival_probability(const DurationSize time, const FuelCodeSize& in_fuel)
  const
{
  const auto t = time_index(time, weather_->minDate());
  const auto& by_fuel = survival_probability_.at(in_fuel);
  if (by_fuel.size() <= t)
  {
    // always survive if out of weather range
    return 1.0;
  }
  return static_cast<ThresholdSize>(by_fuel.at(t));
}
/**
 * \brief Whether or not the fire survives the conditions
 * \param time Time to use weather from
 * \param cell Cell to use
 * \param time_at_location How long the fire has been in that Cell
 * \return Whether or not the fire survives the conditions
 */
[[nodiscard]] bool Survival::survives(
  const probability::Thresholds& extinction_thresholds,
  const DurationSize time,
  const Cell& cell,
  const DurationSize time_at_location
) const
{
  // HACK: resolve once and fail if not set already
  static const auto& settings = fs::settings::instance();
  if (settings.deterministic)
  {
    // always survive if deterministic
    return true;
  }
  try
  {
    const auto fire_wx = weather_;
    if (nullptr == fire_wx)
    {
      return false;
    }
    const auto wx = fire_wx->at(time);
    // use Mike's table
    // days at location     equivalent DMC
    //                *     54.40794725611335
    //                5     49.77788646253319
    //                4     45.15330890865478
    //                3     40.184467357005346
    //                2     35.025698388961054
    //                1     15.049926856936347
    const auto mc = wx.mcDmcPct();
    if (100 > mc || (109 >= mc && 5 > time_at_location) || (119 >= mc && 4 > time_at_location)
        || (131 >= mc && 3 > time_at_location) || (145 >= mc && 2 > time_at_location)
        || (218 >= mc && 1 > time_at_location))
    {
      return true;
    }
    // we can look by fuel type because the entire landscape shares the weather
    return extinction_thresholds.at(time) < survival_probability(time, cell.fuelCode());
  }
  catch (const std::out_of_range&)
  {
    // no weather, so don't survive
    return false;
  }
}
}   // namespace fs::survival
