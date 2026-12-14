/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef FS_STRICT_TYPE_H
#define FS_STRICT_TYPE_H
#include "../stdafx.h"
namespace fs
{
namespace units
{
template <size_t N>
struct UnitType
{
  consteval explicit UnitType(const char (&str)[N]) { std::copy_n(str, N, value); }
  char value[N];
  auto operator<=>(const UnitType&) const = default;
  bool operator==(const UnitType&) const = default;
};
static constexpr UnitType Unitless{"unitless"};
static constexpr UnitType Celsius{"degrees Celsius"};
static constexpr UnitType Percent{"percent"};
static constexpr UnitType KilometresPerHour{"km/h"};
static constexpr UnitType CompassDegrees{"degrees"};
static constexpr UnitType CompassRadians{"radians"};
static constexpr UnitType MillimetresAccumulated{"mm accumulated"};
}   // namespace units
/**
 * \brief A wrapper around a ValueType to ensure correct types are used.
 */
template <
  class ConcreteType,
  units::UnitType Units = units::Unitless,
  class ValueType = MathSize,
  int InvalidValue = -1>
struct StrictType
{
  using T = StrictType<ConcreteType, Units, ValueType, InvalidValue>;
  using concrete_type = ConcreteType;
  static constexpr auto units = Units;
  using value_type = ValueType;
  static constexpr auto invalid_value = InvalidValue;
  static consteval ConcreteType Zero() { return ConcreteType{0.0}; };
  static consteval ConcreteType Invalid()
  {
    return ConcreteType{static_cast<ValueType>(InvalidValue)};
  };
  ValueType value{static_cast<ValueType>(0.0)};
  constexpr StrictType() = default;
  constexpr explicit StrictType(const ValueType value) noexcept : value(value)
  {
    // HACK: ensure we're always using
    //       struct X : public StrictType<X>
    static_assert(
      std::is_same_v<decltype(*this), StrictType<ConcreteType, Units, ValueType, InvalidValue>&>,
      "Different types"
    );
    static_assert(std::is_same_v<decltype(*this), T&>, "Different types");
    static_assert(
      std::is_same_v<T, StrictType<ConcreteType, Units, ValueType, InvalidValue>>, "Different types"
    );
    static_assert(std::is_convertible_v<ConcreteType, T>, "Different types");
    // // doesn't work in this direction
    // static_assert(std::is_convertible_v<T, ConcreteType>, "Different types");
  }
  constexpr StrictType(T&& rhs) noexcept = default;
  constexpr StrictType(const T& rhs) noexcept = default;
  T& operator=(T&& rhs) noexcept = default;
  T& operator=(const T& rhs) noexcept = default;
  constexpr auto operator==(const T& rhs) const { return value == as_value(rhs); }
  constexpr auto operator<=>(const T& rhs) const { return value <=> as_value(rhs); }
  [[nodiscard]] constexpr ConcreteType operator+(const T& rhs) const noexcept
  {
    // HACK: avoid narrowing conversion warning
    return ConcreteType{static_cast<ValueType>(value + as_value(rhs))};
  }
  [[nodiscard]] constexpr ConcreteType operator-(const T& rhs) const noexcept
  {
    // HACK: avoid narrowing conversion warning
    return ConcreteType{static_cast<ValueType>(value - as_value(rhs))};
  }
  // NOTE: should dividing by same type remove units?
  [[nodiscard]] constexpr ConcreteType operator*(const ValueType& rhs) const noexcept
  {
    return ConcreteType{value * rhs};
  }
  [[nodiscard]] constexpr ConcreteType operator/(const ValueType& rhs) const noexcept
  {
    return ConcreteType{value / rhs};
  }
  constexpr T& operator+=(const T& rhs) noexcept
  {
    value += as_value(rhs);
    return *this;
  }
  constexpr T& operator-=(const T& rhs) noexcept
  {
    value -= as_value(rhs);
    return *this;
  }
  constexpr T& operator*=(const T& rhs) noexcept
  {
    value *= as_value(rhs);
    return *this;
  }
  constexpr T& operator/=(const T& rhs) noexcept
  {
    value /= as_value(rhs);
    return *this;
  }
  operator string() noexcept { return string(value); }
};
template <class ConcreteType, units::UnitType Units, class ValueType, int InvalidValue>
[[nodiscard]] constexpr ConcreteType operator*(
  const ValueType& rhs,
  const StrictType<ConcreteType, Units, ValueType, InvalidValue>& lhs
) noexcept
{
  return ConcreteType{rhs * as_value(lhs)};
}
template <class ConcreteType, units::UnitType Units, class ValueType, int InvalidValue>
[[nodiscard]] constexpr ConcreteType abs(
  const StrictType<ConcreteType, Units, ValueType, InvalidValue>& lhs
) noexcept
{
  return ConcreteType{abs(as_value(lhs))};
}
// NOTE: dividing non-units by units makes no sense?
// template <class ConcreteType, units::UnitType Units, class ValueType, int InvalidValue>
// [[nodiscard]] constexpr ConcreteType operator/(
//   const ValueType& rhs,
//   const StrictType<ConcreteType, Units, ValueType, InvalidValue>& lhs
// ) noexcept
// {
//   return ConcreteType{rhs / as_value(lhs)};
// }
template <class ConcreteType, fs::units::UnitType Units, class ValueType, int InvalidValue>
std::ostream& operator<<(
  std::ostream& os,
  const fs::StrictType<ConcreteType, Units, ValueType, InvalidValue>& v
)
{
  os << as_value(v);
  return os;
}
}   // namespace fs
#endif
