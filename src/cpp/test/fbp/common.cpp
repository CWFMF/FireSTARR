/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "common.h"
namespace fs::testing
{
std::tuple<const FuelType*, const FuelType*> by_name(const string name)
{
  static const auto& settings = settings::instance();
  static const auto& lookup_path = settings.fuel_lookup;
  static const auto old_path =
    fuelold::LazyFuelOldLookup(lookup_path.dir_root(), lookup_path.path());
  static const auto& lookup_a = lookup_path.lookup();
  static const auto& lookup_b = old_path.lookup();
  const auto n = fuel::simplify_fuel_name(name);
  auto a = lookup_a.bySimplifiedName(n);
  auto b = lookup_b.bySimplifiedName(n);
  // HACK: can't get reference properly when options has default value
  return {a, b};
}
int cmp_int(int& lhs, int rhs)
{
  // assign and return first non-zero value
  lhs = 0 == lhs ? rhs : lhs;
  return lhs;
}
int cmp_int(int& lhs, const std::partial_ordering& rhs)
{
  // keep first non-zero value
  lhs = 0 == lhs ? (std::is_lt(rhs) ? -1 : 1) : lhs;
  return lhs;
}
int compare_spread(
  const string name,
  const FuelType* a,
  const FuelType* b,
  const FuelCompareOptions options
)
{
  static const MathSize CELL_SIZE{100.0};
  static const vector<SlopeSize> slopes{0, 15, 30};
  static const vector<AspectSize> aspects{0, 15, 25, 35, 45, 55};
  // duration is in minutes
  auto show_offset = [=](const ROSOffset& o) {
    const auto intensity{o.intensity()};
    const auto ros{o.ros()};
    const auto direction{o.raz()};
    // offsets are in fraction of a cell per minute
    const auto offset{o.offset()};
    cout << std::format(
      " ({:d} kW/m; {:0.100g} m/min @{:03d} == ({:0.100g}, {:0.100g}))\n",
      intensity,
      as_value(ros),
      direction.asDegreesSize(),
      offset.x * CELL_SIZE,
      offset.y * CELL_SIZE
    );
  };
  static const auto FFMC_RANGE = range(0.0, 101.0, 1.0);
  static const auto DMC_SMALL_RANGE = range(0.0, 200.0, 47.0);
  static const auto DMC_RANGE = range(0.0, 200.0, 7.0);
  size_t count_comparisons{0};
  logging::debug(
    "compare_spread({:s}, {:s}, {:s})", name.c_str(), FuelType::safeName(a), FuelType::safeName(b)
  );
  // HACK: use less options for things with nd values (just grass?)
  const auto dmc_values = options.nd_values.size() > 1 ? DMC_SMALL_RANGE : DMC_RANGE;
  static auto it = [&]() {
    vector<std::tuple<int, MathSize, MathSize, MathSize, SlopeSize, AspectSize>> results{};
    for (auto nd : options.nd_values)
    {
      logging::extensive("nd {:d}", nd);
      for (auto ffmc : FFMC_RANGE)
      {
        logging::extensive("ffmc {:0.100g}", ffmc);
        for (auto dmc : dmc_values)
        {
          logging::extensive("dmc {:0.100g}", dmc);
          // for (auto bui : options.bui_values)
          {
            for (auto dc : options.dc_values)
            // for (auto dc : range(0.0, std::ranges::max(options.dc_values), 17.0))
            {
              logging::extensive("dc {:0.100g}", dc);
              for (auto slope : slopes)
              {
                logging::extensive("slope {:d}", slope);
                for (auto aspect : aspects)
                {
                  results.emplace_back(nd, ffmc, dmc, dc, slope, aspect);
                }
              }
            }
          }
        }
      }
    }
    return results;
  }();
  return std::transform_reduce(
#if !defined(__APPLE__) || !defined(__clang__)
    // apple clang doesn't support this?
    std::execution::par_unseq,
#endif
    it.begin(),
    it.end(),
    0,
    first_non_zero,
    [&](const auto& v) -> int {
      static const DurationSize TIME{INVALID_TIME};
      // HACK: 0.0 is causing offsets to be generated in grass
      static const MathSize MIN_ROS{1E-6};
      auto& [nd, ffmc, dmc, dc, slope, aspect] = v;
      const FwiWeather weather{Weather::Invalid(), Ffmc{ffmc}, Dmc{dmc}, Dc{dc}};
      ++count_comparisons;
      logging::extensive("aspect {:d}", aspect);
      const auto make_info = [&]() -> string {
        return std::format(
          "compare_spread() size failed for name: {:s}; ffmc:{:0.100g}; dmc:{:0.100g}; dc:{:0.100g}; nd:{:d}; slope:{:d}; aspect: {:d}",
          name,
          ffmc,
          dmc,
          dc,
          nd,
          slope,
          aspect
        );
      };
      // HACK: this constructor ignores fuel part of this
      const auto key = Cell::key(Cell::hashCell(slope, aspect, static_cast<FuelCodeSize>(0)));
      const SpreadInfo spread_a{a, TIME, MIN_ROS, CELL_SIZE, key, nd, weather, weather};
      const SpreadInfo spread_b{b, TIME, MIN_ROS, CELL_SIZE, key, nd, weather, weather};
      int r{0};
      auto do_cmp = [&](const auto& lhs, const auto& rhs, const auto& for_value) {
        return cmp(r, lhs, rhs, [&]() -> string {
          return std::format("{} {}", make_info(), for_value);
        });
      };
      auto do_cmp_tolerance = [&](const auto& lhs, const auto& rhs, const auto& for_value) {
        return cmp_tolerance(r, lhs, rhs, [&]() -> string {
          return std::format("{} {}", make_info(), for_value);
        });
      };
      do_cmp(spread_a.foliarMoisture(), spread_b.foliarMoisture(), "foliarMoisture");
      do_cmp(
        a->calculateIsf(spread_a, as_value(weather.isi())),
        b->calculateIsf(spread_b, as_value(weather.isi())),
        "calculateIsf"
      );
      do_cmp(
        a->crownRateOfSpread(as_value(weather.isi()), spread_a.foliarMoisture()),
        b->crownRateOfSpread(as_value(weather.isi()), spread_b.foliarMoisture()),
        "crownRateOfSpread"
      );
      {
        // HACK: pull section out of SpreadInfo for test
        const auto ffmc_effect = weather.ffmcEffect();
        const auto& wsv = weather.wind().speed;
        const auto back_isi = ffmc_effect * calculate_standard_back_isi_wsv(as_value(wsv));
        const auto bui_eff_a = a->buiEffect(as_value(weather.bui()));
        const auto bui_eff_b = b->buiEffect(as_value(weather.bui()));
        do_cmp(bui_eff_a, bui_eff_b, "bui_eff");
        auto back_ros_a = a->calculateRos(nd, weather, back_isi);
        auto back_ros_b = b->calculateRos(nd, weather, back_isi);
        do_cmp_tolerance(back_ros_a, back_ros_b, "back_ros");
        auto back_ros_bui_eff_a = a->calculateRos(nd, weather, back_isi) * bui_eff_a;
        auto back_ros_bui_eff_b = b->calculateRos(nd, weather, back_isi) * bui_eff_b;
        do_cmp_tolerance(back_ros_bui_eff_a, back_ros_bui_eff_b, "back_ros_bui_eff");
        // whether or not this is crown, this should give the same value
        // if (is_crown_)
        {
          auto sfc_a = a->surfaceFuelConsumption(weather);
          auto sfc_b = b->surfaceFuelConsumption(weather);
          do_cmp(sfc_a, sfc_b, "sfc");
          const auto csi_a = a->criticalSurfaceIntensity(spread_a);
          const auto csi_b = a->criticalSurfaceIntensity(spread_b);
          do_cmp(csi_a, csi_b, "csi");
          auto rso_a = FuelType::criticalRos(sfc_a, csi_a);
          auto rso_b = FuelType::criticalRos(sfc_b, csi_b);
          do_cmp(rso_a, rso_b, "rso");
          auto cfb_a = a->crownFractionBurned(back_ros_a, rso_a);
          auto cfb_b = b->crownFractionBurned(back_ros_b, rso_b);
          do_cmp(cfb_a, cfb_b, "cfb");
          auto fm_a = spread_a.foliarMoisture();
          auto fm_b = spread_b.foliarMoisture();
          do_cmp(fm_a, fm_b, "fm");
          const auto rsc_a = a->crownRateOfSpread(as_value(weather.isi()), fm_a);
          const auto rsc_b = b->crownRateOfSpread(as_value(weather.isi()), fm_b);
          do_cmp(rsc_a, rsc_b, "rsc");
          back_ros_a = a->finalRos(fm_a, back_isi, cfb_a, back_ros_bui_eff_a);
          back_ros_b = b->finalRos(fm_b, back_isi, cfb_b, back_ros_bui_eff_b);
          do_cmp_tolerance(back_ros_a, back_ros_b, "back_ros final");
        }
      }
      const auto offsets_a = spread_a.offsets();
      const auto offsets_b = spread_b.offsets();
      const auto head_ros = spread_a.headRos();
      static constexpr MathSize ROS_MINIMAL{1.0};
      logging::verbose(
        "compare_spread() [{:d}] {:s}spreading for ffmc:{:0.100g}; dmc:{:0.100g}; dc:{:0.100g}; nd:{:d}; slope:{:d}; aspect: {:d}",
        count_comparisons,
        spread_a.isNotSpreading() ? "not "
        : head_ros < ROS_MINIMAL  ? "minimal "
                                  : "",
        ffmc,
        dmc,
        dc,
        nd,
        slope,
        aspect
      );
      const auto show_offsets =
        logging::should_log(logging::level::verbose) && head_ros >= ROS_MINIMAL;
      if (offsets_a.size() != offsets_b.size())
      {
        logging::error(
          "compare_spread() size failed for name: {:s}; ffmc:{:0.100g}; dmc:{:0.100g}; dc:{:0.100g}; nd:{:d}; slope:{:d}; aspect: {:d}",
          name.c_str(),
          ffmc,
          dmc,
          dc,
          nd,
          slope,
          aspect
        );
        do_cmp(offsets_a.size(), offsets_b.size(), "compare_spread() size");
        // return here since no point in comparing if not same number of offsets
        return r;
      }
      if (show_offsets)
      {
        cout << "Offsets are: [";
      }
      for (size_t i = 0; i < offsets_a.size(); ++i)
      {
        const auto pt_a{offsets_a.at(i)};
        const auto pt_b{offsets_b.at(i)};
        if (show_offsets)
        {
          show_offset(pt_a);
        }
        // HACK: keep previous value so we can use do_cmp()
        const auto r_prev = r;
        r = 0;
        do_cmp(pt_a.intensity(), pt_b.intensity(), "intensity");
        do_cmp(pt_a.ros(), pt_b.ros(), "ros");
        do_cmp(pt_a.raz(), pt_b.raz(), "raz");
        do_cmp(pt_a.offset().x, pt_b.offset().x, "offset.x");
        do_cmp(pt_a.offset().y, pt_b.offset().y, "offset.y");
        if (auto cmp_overall = pt_a <=> pt_b; 0 != cmp_overall)
        {
          if (!show_offsets)
          {
            show_offset(pt_a);
          }
          cout << " != ";
          show_offset(pt_b);
          cout << "\n";
          logging::error(
            "compare_spread() pt failed for name: {:s}; ffmc:{:0.100g}; dmc:{:0.100g}; dc:{:0.100g}; nd:{:d}; slope:{:d}; aspect: {:d}",
            name.c_str(),
            ffmc,
            dmc,
            dc,
            nd,
            slope,
            aspect
          );
          do_cmp(
            spread_a.crownFractionBurned(), spread_b.crownFractionBurned(), "crownFractionBurned"
          );
          do_cmp(spread_a.maxIntensity(), spread_b.maxIntensity(), "maxIntensity");
          do_cmp(spread_a.isNotSpreading(), spread_b.isNotSpreading(), "isNotSpreading");
          do_cmp(spread_a.nd(), spread_b.nd(), "nd");
          do_cmp(spread_a.time(), spread_b.time(), "time");
          do_cmp(spread_a.lengthToBreadth(), spread_b.lengthToBreadth(), "lengthToBreadth");
          do_cmp(spread_a.percentSlope(), spread_b.percentSlope(), "percentSlope");
          do_cmp(spread_a.slopeAzimuth(), spread_b.slopeAzimuth(), "slopeAzimuth");
          do_cmp(spread_a.headRos(), spread_b.headRos(), "headRos");
          do_cmp(spread_a.headDirection(), spread_b.headDirection(), "headDirection");
          do_cmp(spread_a.slopeFactor(), spread_b.slopeFactor(), "slopeFactor");
          do_cmp(spread_a.foliarMoisture(), spread_b.foliarMoisture(), "foliarMoisture");
          do_cmp(spread_a.isInvalid(), spread_b.isInvalid(), "isInvalid");
          do_cmp(
            spread_a.crownFractionBurned(), spread_b.crownFractionBurned(), "crownFractionBurned"
          );
          do_cmp(
            spread_a.crownFuelConsumption(), spread_b.crownFuelConsumption(), "crownFuelConsumption"
          );
          do_cmp(spread_a.fireDescription(), spread_b.fireDescription(), "fireDescription");
          do_cmp(
            spread_a.surfaceFuelConsumption(),
            spread_b.surfaceFuelConsumption(),
            "surfaceFuelConsumption"
          );
          do_cmp(
            spread_a.totalFuelConsumption(), spread_b.totalFuelConsumption(), "totalFuelConsumption"
          );
          if (0 != r)
          {
            logging::error("compare_spread() pt == {}", r);
            return r;
          }
          r = r_prev;
        }
      }
      if (show_offsets)
      {
        cout << "]\n";
      }
      logging::verbose("compare_spread() == 0 with {:d} comparisons", count_comparisons);
      return r;
    }
  );
}
int compare_fuel_basic(
  const string name,
  const FuelType* f_a,
  const FuelType* f_b,
  const FuelCompareOptions options
)
{
  if (nullptr == f_a)
  {
    logging::error("Invalid FuelTypeA");
    return -1;
  }
  if (nullptr == f_b)
  {
    logging::error("Invalid FuelTypeB");
    return 1;
  }
  const FuelType& a = *f_a;
  const FuelType& b = *f_b;
  const auto n_nd = options.nd_values.size();
  const auto n_bui = options.bui_values.size();
  const auto n_dc = options.dc_values.size();
  const auto n_isi = RANGE_ISI.size();
  static const auto n_mc_fraction = RANGE_MC_FRACTION.size();
  static const auto n_wind_speed = RANGE_WIND_SPEED.size();
  static const auto n_bui_effect = RANGE_BUI_EFFECT.size();
  static const auto n_cfb = RANGE_CFB.size();
  const auto n_loop = n_nd * n_bui * n_dc * n_isi;
  const auto n_total = n_loop + n_mc_fraction + n_wind_speed + n_bui_effect + n_cfb;
  int r{0};
  cmp_int(
    r,
    compare_fuel_valid(
      name,
      f_a,
      f_b,
      [&]() -> string {
        return std::format(
          "(({} nds X {} buis X {} dcs X {} isis) + {} mc_fractions + {} wind_speeds' + {} bui_effects + {} cfbs = {} combinations",
          n_nd,
          n_bui,
          n_dc,
          n_isi,
          n_mc_fraction,
          n_wind_speed,
          n_bui_effect,
          n_cfb,
          n_total
        );
        ;
      }
    )
  );
  //
  // FuelType
  //
  // cmp(r,a.isValid(), b.isValid(), "isValid");
  cmp(r, FuelType::safeCode(&a), FuelType::safeCode(&b), "safeCode");
  cmp(r, FuelType::safeName(&a), FuelType::safeName(&b), "safeName");
  cmp(r, a.cfl(), b.cfl(), "cfl");
  cmp(r, a.canCrown(), b.canCrown(), "canCrown");
  cmp(r, a.cbh(), b.cbh(), "cbh");
  // ThresholdSize survivalProbability(const FwiWeather& wx) const noexcept
  cmp_range(
    r,
    "buiEffect()",
    "bui",
    [&](const auto& v) { return a.buiEffect(v); },
    [&](const auto& v) { return b.buiEffect(v); },
    EPSILON,
    RANGE_BUI_EFFECT
  );
  cmp_range(
    r,
    "crownConsumption()",
    "cfb",
    [&](const auto& v) { return a.crownConsumption(v); },
    [&](const auto& v) { return b.crownConsumption(v); },
    EPSILON,
    RANGE_CFB
  );
  // MathSize calculateRos(int nd, const FwiWeather& wx, const ____RoundedValue____& isi) const
  // need to check breakpoints
  // - BUI 80 (D2)
  // - DC 500 (O1)
  // FIX: use some weird increments to do less but not always have __0.0
  static auto it_nds = [&]() {
    vector<std::tuple<int, MathSize, MathSize>> results{};
    for (auto nd : options.nd_values)
    {
      for (auto bui : options.bui_values)
      {
        // logging::verbose("bui {:0.100g}", bui);
        // for (auto dc : range(0.0, 2000.0, 7.0))
        for (auto dc : options.dc_values)
        {
          results.emplace_back(nd, bui, dc);
        }
      }
    }
    return results;
  }();
  cmp_int(
    r,
    std::transform_reduce(
#if !defined(__APPLE__) || !defined(__clang__)
      // apple clang doesn't support this?
      std::execution::par_unseq,
#endif
      it_nds.begin(),
      it_nds.end(),
      0,
      first_non_zero,
      [&](const auto& v) {
        auto& [nd_binding, bui, dc] = v;
        // HACK: avoid 'reference to local binding 'nd' declared in enclosing lambda expression'
        auto nd = nd_binding;
        // logging::verbose("dc {:0.100g}", dc);
        const FwiWeather wx{
          Weather::Zero(), Ffmc::Zero(), Dmc::Zero(), Dc{dc}, Isi::Zero(), Bui{bui}, Fwi::Zero()
        };
        const string msg =
#ifndef NDEBUG
          logging::should_log(logging::level::verbose)
            ? std::format("calculateRos(nd={}, bui={}, dc={})", nd, bui, dc)
            :
#endif
            "calculateRos()";
        return compare_range(
          msg.c_str(),
          "isi",
          [=, &a](const auto& v) { return a.calculateRos(nd, wx, v); },
          [=, &b](const auto& v) { return b.calculateRos(nd, wx, v); },
          EPSILON,
          RANGE_ISI
        );
      }
    )
  );
  // MathSize surfaceFuelConsumption(const FwiWeather& weather) const
  cmp_range(
    r,
    "lengthToBreadth()",
    "ws",
    [=, &a](const auto& v) { return a.lengthToBreadth(v); },
    [=, &b](const auto& v) { return b.lengthToBreadth(v); },
    EPSILON,
    RANGE_WIND_SPEED
  );
  // cmp(r,a.name(), b.name(), "name");
  // cmp(r,a.code(), b.code(), "code");
  return cmp_int(
    r,
    compare_spread(
      name, static_cast<const FuelType*>(&a), static_cast<const FuelType*>(&b), options
    )
  );
}
vector<int> all_nd_values() noexcept
{
  using namespace fs::fuelold;
  static constexpr MathSize BOUNDS_CANADA_LAT_MIN = 41;
  static constexpr MathSize BOUNDS_CANADA_LAT_MAX = 84;
  static constexpr MathSize BOUNDS_CANADA_LON_MIN = -141;
  static constexpr MathSize BOUNDS_CANADA_LON_MAX = -52;
  // FIX: use some weird increments to do less but not always have __.0
  static constexpr MathSize DEGREE_INCREMENT = 0.7;
  // static constexpr MathSize ELEVATION_CANADA_MAX = 5959;
  static constexpr MathSize ELEVATION_EARTH_MIN = -418;
  static constexpr MathSize ELEVATION_EARTH_MAX = 8848;
  static constexpr MathSize ELEVATION_INCREMENT = 113;
  // - nd for different latitudes
  //   - elevation 0
  // static const auto latitudes = range(-90.0, 90.0, DEGREE_INCREMENT);
  static const auto latitudes =
    range(BOUNDS_CANADA_LAT_MIN, BOUNDS_CANADA_LAT_MAX, DEGREE_INCREMENT);
  // static const auto longitudes = range(-180.0, 180.0, DEGREE_INCREMENT);
  static const auto longitudes =
    range(BOUNDS_CANADA_LON_MIN, BOUNDS_CANADA_LON_MAX, DEGREE_INCREMENT);
  static const auto elevations =
    range(ELEVATION_EARTH_MIN, ELEVATION_EARTH_MAX, ELEVATION_INCREMENT);
  logging::info(
    "Checking ({:d} latitudes X {:d} longitudes X {:d} elevations) = {:d} combinations",
    latitudes.size(),
    longitudes.size(),
    elevations.size(),
    latitudes.size() * longitudes.size() * elevations.size()
  );
  // CHECK: FIX: how are nd values 400+?
  static const auto nd_ref_values = [&]() {
    set<int> values{};
    for (auto latitude : latitudes)
    {
      for (auto longitude : longitudes)
      {
        for (auto elevation : elevations)
        {
          const Point pt{latitude, longitude};
          const auto nd_ref = calculate_nd_ref_for_point(static_cast<int>(elevation), pt);
          values.emplace(nd_ref);
          logging::verbose(
            "now have {:d} values for nd: {}, {:0.100g} gives nd_ref {:d}",
            values.size(),
            pt,
            elevation,
            nd_ref
          );
        }
      }
    }
    return values;
  }();
  logging::info("Generating nd values");
  static const auto nd_values = [&]() {
    set<int> values{};
    for (int day : range_int(0, 366, 1))
    {
      for (auto nd_ref : nd_ref_values)
      {
        logging::verbose("jd {:d}", day);
        // from calculate_nd_for_point(const Day day, const int elevation, const Point& point)
        const auto nd = static_cast<int>(abs(day - nd_ref));
        values.emplace(nd);
      }
    }
    return values;
  }();
  static const auto [min_nd, max_nd] = [&]() {
    auto min_nd = std::numeric_limits<int>::max();
    auto max_nd = std::numeric_limits<int>::min();
    for (auto nd : nd_values)
    {
      min_nd = min(min_nd, nd);
      max_nd = max(max_nd, nd);
    }
    return std::pair{min_nd, max_nd};
  }();
  logging::info("Done generating nd values");
  const bool is_consecutive{static_cast<size_t>(max_nd - min_nd + 1) == nd_values.size()};
  logging::info(
    "Have {:d} nd values between {:d} and {:d} that are {:s}",
    nd_values.size(),
    min_nd,
    max_nd,
    is_consecutive ? "consecutive" : "non-consecutive"
  );
  logging::info("Returning {} nd values", nd_values.size());
  vector<int> result{nd_values.begin(), nd_values.end()};
  return result;
}
vector<int> get_nd_values() noexcept
{
  using namespace fs::fuelold;
  logging::info("Generating nd values");
  // the whole all_nd_values() function ends up just generating 0 to 422 inclusive
  static const auto nd_values = []() {
    vector<int> v{};
    v.resize(423);
    std::iota(std::begin(v), std::end(v), 0);
    return v;
  }();
#ifndef NDEBUG
  static const auto nd_values_generated = all_nd_values();
  logging::check_equal(nd_values.size(), nd_values_generated.size(), "nd_values.size()");
  for (size_t i = 0; i < nd_values.size(); ++i)
  {
    logging::check_equal(nd_values[i], nd_values_generated[i], [&]() -> string {
      return std::format("nd_values {}", i);
    });
  }
  // generated from:
  const auto s = format_list(nd_values);
  logging::info("Have {} nd values", nd_values.size());
  logging::info("Code for generated nd values would be:\nvector<int> nd_values{};", s.c_str());
#endif
  // pick less items as numbers get higher
  static const auto subset = [&]() {
    vector<int> result{};
    size_t increment{1};
    for (size_t i = 0; i < nd_values.size(); i += increment, ++increment)
    {
      result.emplace_back(nd_values[i]);
    }
    return result;
  }();
#ifndef NDEBUG
  const auto str_subset = format_list(subset);
  logging::info("Have {} nd values in subset", subset.size());
  logging::info(
    "Code for generated nd values would be:\nvector<int> subset{};", str_subset.c_str()
  );
#endif
  return subset;
}
template <class F>
  requires StringFunction<F>
int compare_fuel_valid_by_name(const string name, const F& create_msg)
{
  auto [f_a, f_b] = by_name(name);
  return compare_fuel_valid(name, f_a, f_b, create_msg);
}
int compare_fuel_valid_by_name(const string name, const char* msg)
{
  return compare_fuel_valid_by_name(name, [&]() -> string { return msg; });
}
const FuelCompareOptions& fuel_compare_default()
{
  static const FuelCompareOptions f{};
  return f;
}
const FuelCompareOptions& fuel_compare_deciduous()
{
  static const FuelCompareOptions f{.bui_values = BUI_RANGE_DEFAULTS};
  return f;
}
const FuelCompareOptions& fuel_compare_grass()
{
  // HACK: initialize here so nd_all_values is set
  static const auto nd = get_nd_values();
  static const FuelCompareOptions f{.nd_values = nd, .dc_values = DC_VALUES_GRASS};
  return f;
}
}
