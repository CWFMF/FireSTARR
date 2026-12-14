/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef FS_FUEL_OLD_LOOKUP_H
#define FS_FUEL_OLD_LOOKUP_H
#include "../../fs/stdafx.h"
#include "../../fs/fuel/FuelType.h"
#include "../../fs/grid/Cell.h"
#include "../../fs/util/Util.h"
#include "FuelTypeOld.h"
namespace fs::fuelold
{
using fuel::FuelType;
class FuelOldLookupImpl;
/**
 * \brief Provides ability to look up a fuel type based on name or code.
 */
class FuelOldLookup
{
public:
  ~FuelOldLookup() = default;
  /**
   * \brief Construct by reading from a file
   * \param filename File to read from. Uses .lut format from Prometheus
   */
  explicit FuelOldLookup(const char* filename);
  FuelOldLookup(const FuelOldLookup& rhs) noexcept = default;
  FuelOldLookup(FuelOldLookup&& rhs) noexcept = default;
  FuelOldLookup& operator=(const FuelOldLookup& rhs) noexcept = default;
  FuelOldLookup& operator=(FuelOldLookup&& rhs) noexcept = default;
  /**
   * \brief Look up a FuelType based on the given code
   * \param value Value to use for lookup
   * \param nodata Value that represents no data
   * \return FuelType based on the given code
   */
  [[nodiscard]] const FuelType* codeToFuel(FuelSize value, FuelSize nodata) const;
  /**
   * \brief List all fuels and their codes
   */
  void listFuels() const;
  /**
   * \brief Look up the original code for the given FuelType
   * \param value Value to use for lookup
   * \return code for the given FuelType
   */
  [[nodiscard]] FuelSize fuelToCode(const FuelType* fuel) const;
  /**
   * \brief Look up a FuelType ba1ed on the given code
   * \param value Value to use for lookup
   * \param nodata Value that represents no data
   * \return FuelType based on the given code
   */
  [[nodiscard]] const FuelType* operator()(FuelSize value, FuelSize nodata) const;
  /**
   * \brief Retrieve set of FuelTypes that are used in the lookup table
   * \return set of FuelTypes that are used in the lookup table
   */
  [[nodiscard]] set<const FuelType*> usedFuels() const;
  /**
   * \brief Look up a FuelType based on the given name
   * \param name Name of the fuel to find
   * \return FuelType based on the given name
   */
  [[nodiscard]] const FuelType* byName(const string_view name) const;
  /**
   * \brief Look up a FuelType based on the given simplified name
   * \param name Simplified name of the fuel to find
   * \return FuelType based on the given name
   */
  [[nodiscard]] const FuelType* bySimplifiedName(const string_view name) const;
  /**
   * \brief Array of all FuelTypes available to be used in simulations
   */
  static const array<const FuelType*, NUMBER_OF_FUELS> Fuels;

private:
  /**
   * \brief Implementation class for FuelLookup
   */
  shared_ptr<FuelOldLookupImpl> impl_{nullptr};
};
/**
 * \brief Look up a FuelType based on the given code
 * \param code Value to use for lookup
 * \return FuelType based on the given code
 */
[[nodiscard]] const FuelType* fuel_by_code(const FuelCodeSize& code);
/**
 * \brief Get FuelType based on the given cell
 * \param cell Cell to retrieve FuelType for
 * \return FuelType based on the given cell
 */
[[nodiscard]] const FuelType* check_fuel(const Cell& cell);
/**
 * \brief Whether or not there is no fuel in the Cell
 * \param cell Cell to check
 * \return Whether or not there is no fuel in the Cell
 */
[[nodiscard]] bool is_null_fuel(const FuelType* fuel);
/**
 * \brief Whether or not there is no fuel in the Cell
 * \param cell Cell to check
 * \return Whether or not there is no fuel in the Cell
 */
[[nodiscard]] bool is_null_fuel(const Cell& cell);
class LazyFuelOldLookup : public LazyPath
{
public:
  using LazyPath::LazyPath;
  const FuelOldLookup& lookup() const;
  LazyFuelOldLookup& operator=(const LazyFuelOldLookup& rhs) noexcept;
  LazyFuelOldLookup& operator=(LazyFuelOldLookup&& rhs) noexcept;
  LazyFuelOldLookup& operator=(const string& path) noexcept;

protected:
  mutable unique_ptr<FuelOldLookup> fuel_lookup_{nullptr};
};
}   // namespace fs::fuelold
#endif
