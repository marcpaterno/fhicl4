#ifndef fhiclcpp4_mp_units_Quantity_h
#define fhiclcpp4_mp_units_Quantity_h

// ======================================================================
//
// Quantity: C++23 diagnostic facade over mp_units::quantity with a
// 1-line C++26 migration seam and explicit boundary firewall helpers.
//
// BasicQuantity<U, Rep> is parameterized by the unit *type* U so failed
// compile-time operations emit 1-sentence static_assert diagnostics
// free of C++23 structural NTTP brace noise.
//
// Quantity<U, Rep> is a value-parameterized alias matching
// mp_units::quantity<U, Rep>:
//   fhicl4::Atom<fhicl4::Quantity<mm>> pitch{Name{"pitch"}};
//   fhicl4::Atom<fhicl4::Quantity<fb, float>> xsec{Name{"xsec"}};
//
// C++26 Migration Seam:
//   When C++26 constexpr throwing constraints (P3068) are available,
//   Quantity collapses to:
//     template <::mp_units::Unit auto U, typename Rep = double>
//     using Quantity = ::mp_units::quantity<U, Rep>;
//
// ======================================================================

#include "fhiclcpp4/mp_units/detail/extract.h"

#include <mp-units/framework.h>

#include <compare>
#include <concepts>
#include <ostream>
#include <type_traits>

namespace fhicl4 {

  template <::mp_units::Unit U, typename Rep = double>
  class BasicQuantity;

  namespace detail {
    template <typename MpQty>
    [[nodiscard]] constexpr auto
    wrap_mp_quantity(MpQty q) noexcept
    {
      using ResU = std::remove_cvref_t<decltype(q.unit)>;
      return BasicQuantity<ResU, typename MpQty::rep>{q};
    }
  } // namespace detail

  template <::mp_units::Unit U, typename Rep>
  class BasicQuantity {
  public:
    using unit_type = U;
    using rep = Rep;
    using mp_type = ::mp_units::quantity<U{}, Rep>;

    static constexpr U unit{};

    constexpr BasicQuantity() = default;

    // Single-argument converting constructors below use C++20 explicit(false)
    // deliberately (documenting intent for readers and clang-tidy):
    //   1. Unit expressions such as '5.0 * mm' (which yield mp_units::quantity)
    //      and value-preserving Quantity conversions (e.g., cm -> mm) convert
    //      implicitly in initializers, Atom defaults, and function arguments,
    //      matching the 1-line C++26 mp_units::quantity alias seam.
    //   2. Keeping invalid conversions (Trap 1, Trap 2a, Trap 2b) non-explicit
    //      and unconstrained ensures copy-initialization such as
    //      'Length bad = 5.0;' or 'CrossSection bad = pad;' selects the trap
    //      overload and emits our 1-sentence static_assert rather than a wall
    //      of failed compiler conversion candidates.
    constexpr explicit(false) BasicQuantity(mp_type q) noexcept : q_{q} {}

    [[nodiscard]] static constexpr BasicQuantity
    zero() noexcept
    {
      return BasicQuantity{mp_type::zero()};
    }

    // Trap 1: Constructing a typed Quantity from a bare number.
    template <typename Raw>
      requires std::is_arithmetic_v<Raw>
    constexpr explicit(false) BasicQuantity(Raw)
    {
      static_assert(!sizeof(Raw),
                    "Cannot construct a typed Quantity from a bare number; "
                    "multiply by a unit (e.g., 5.0 * mm) or use "
                    "Quantity::zero().");
    }

    // Trap 2a: Converting between Quantity types (dimensions/kinds or lossy
    // representation).
    template <::mp_units::Unit U2, typename Rep2>
      requires(!std::same_as<BasicQuantity<U2, Rep2>, BasicQuantity>)
    constexpr explicit(false)
      BasicQuantity(BasicQuantity<U2, Rep2> other) noexcept
    {
      using OtherMp = typename BasicQuantity<U2, Rep2>::mp_type;
      using SourceSpecT =
        std::remove_cvref_t<decltype(::mp_units::get_quantity_spec(U2{}))>;
      if constexpr (validate_conversion_<
                      U2,
                      SourceSpecT,
                      std::constructible_from<mp_type, OtherMp>>()) {
        q_ = mp_type{other.unwrap()};
      }
    }

    // Trap 2b: Converting from a raw mp_units::quantity with another unit/rep.
    template <::mp_units::Reference auto R2, typename Rep2>
      requires(!std::same_as<::mp_units::quantity<R2, Rep2>, mp_type>)
    constexpr explicit(false)
      BasicQuantity(::mp_units::quantity<R2, Rep2> other) noexcept
    {
      using MpQty = ::mp_units::quantity<R2, Rep2>;
      using U2 = std::remove_cvref_t<decltype(::mp_units::get_unit(R2))>;
      using SourceSpecT =
        std::remove_cvref_t<decltype(::mp_units::get_quantity_spec(R2))>;
      if constexpr (validate_conversion_<
                      U2,
                      SourceSpecT,
                      std::constructible_from<mp_type, MpQty>>()) {
        q_ = mp_type{other};
      }
    }

    // Trap 3: Implicitly converting a typed Quantity to a bare number.
    template <typename Raw>
      requires std::is_arithmetic_v<Raw>
    constexpr
    operator Raw() const
    {
      static_assert(
        !sizeof(Raw),
        "Cannot implicitly convert a typed Quantity to a bare number; call "
        ".numerical_value_in(unit) to specify the desired output unit.");
      return Raw{};
    }

    [[nodiscard]] constexpr mp_type const&
    unwrap() const noexcept
    {
      return q_;
    }

    constexpr
    operator mp_type() const noexcept
    {
      return q_;
    }

    template <::mp_units::Unit U2>
    [[nodiscard]] constexpr auto
    in(U2 target) const noexcept
    {
      if constexpr (detail::kinds_compatible(U{}, U2{}) &&
                    requires { q_.in(target); }) {
        return detail::wrap_mp_quantity(q_.in(target));
      } else {
        static_assert(
          !sizeof(U2),
          "Cannot convert Quantity via .in(unit): target unit has incompatible "
          "dimension or kind, or conversion is not value-preserving.");
        return BasicQuantity{};
      }
    }

    template <::mp_units::Unit U2>
    [[nodiscard]] constexpr auto
    numerical_value_in(U2 target) const noexcept
    {
      if constexpr (detail::kinds_compatible(U{}, U2{}) &&
                    requires { q_.numerical_value_in(target); }) {
        return q_.numerical_value_in(target);
      } else {
        static_assert(
          !sizeof(U2),
          "Cannot extract .numerical_value_in(unit): target unit has "
          "incompatible dimension or kind, or conversion is not "
          "value-preserving.");
        return Rep{};
      }
    }

    [[nodiscard]] constexpr BasicQuantity
    operator+() const noexcept
    {
      return *this;
    }

    [[nodiscard]] constexpr BasicQuantity
    operator-() const noexcept
    {
      return BasicQuantity{-q_};
    }

    friend std::ostream&
    operator<<(std::ostream& os, BasicQuantity const& q)
    {
      return os << q.q_;
    }

  private:
    // Parameterized by pure types (U2, SourceSpecT) and a bool rather than
    // mp_units::quantity<R2, Rep2> so failed Quantity-to-Quantity conversions
    // do not print C++23 structural NTTP braces ('{{{}, {{}}}}') in compiler
    // 'note: in instantiation of...' backtraces.
    template <::mp_units::Unit U2, typename SourceSpecT, bool Constructible>
    static consteval bool
    validate_conversion_() noexcept
    {
      if constexpr (detail::kinds_compatible(U{}, U2{}) && Constructible) {
        return true;
      } else if constexpr (!detail::kinds_compatible(U{}, U2{}) ||
                           !::mp_units::implicitly_convertible(
                             SourceSpecT{},
                             ::mp_units::get_quantity_spec(U{}))) {
        static_assert(
          !sizeof(U2),
          "Cannot convert Quantity: incompatible physical dimensions or "
          "quantity kinds (e.g., Time to Length, or geometric Area to "
          "CrossSection).");
        return false;
      } else {
        static_assert(
          !sizeof(U2),
          "Cannot convert Quantity: conversion loses precision or truncates "
          "integer representation.");
        return false;
      }
    }

    mp_type q_{};
  };

  // Trap 4: Incompatible addition / subtraction.
  template <::mp_units::Unit U1,
            typename Rep1,
            ::mp_units::Unit U2,
            typename Rep2>
  [[nodiscard]] constexpr auto
  operator+(BasicQuantity<U1, Rep1> lhs, BasicQuantity<U2, Rep2> rhs) noexcept
  {
    if constexpr (detail::kinds_compatible(U1{}, U2{}) &&
                  requires { lhs.unwrap() + rhs.unwrap(); }) {
      return detail::wrap_mp_quantity(lhs.unwrap() + rhs.unwrap());
    } else {
      static_assert(
        !sizeof(U2),
        "Cannot add Quantities with incompatible physical dimensions or kinds "
        "(e.g., Length + Time, or geometric Area + CrossSection).");
      return lhs;
    }
  }

  template <::mp_units::Unit U1,
            typename Rep1,
            ::mp_units::Unit U2,
            typename Rep2>
  [[nodiscard]] constexpr auto
  operator-(BasicQuantity<U1, Rep1> lhs, BasicQuantity<U2, Rep2> rhs) noexcept
  {
    if constexpr (detail::kinds_compatible(U1{}, U2{}) &&
                  requires { lhs.unwrap() - rhs.unwrap(); }) {
      return detail::wrap_mp_quantity(lhs.unwrap() - rhs.unwrap());
    } else {
      static_assert(
        !sizeof(U2),
        "Cannot subtract Quantities with incompatible physical dimensions or "
        "kinds.");
      return lhs;
    }
  }

  template <::mp_units::Unit U1,
            typename Rep1,
            ::mp_units::Unit U2,
            typename Rep2>
  [[nodiscard]] constexpr auto
  operator*(BasicQuantity<U1, Rep1> lhs, BasicQuantity<U2, Rep2> rhs) noexcept
  {
    return detail::wrap_mp_quantity(lhs.unwrap() * rhs.unwrap());
  }

  template <::mp_units::Unit U1,
            typename Rep1,
            ::mp_units::Unit U2,
            typename Rep2>
  [[nodiscard]] constexpr auto
  operator/(BasicQuantity<U1, Rep1> lhs, BasicQuantity<U2, Rep2> rhs) noexcept
  {
    return detail::wrap_mp_quantity(lhs.unwrap() / rhs.unwrap());
  }

  template <::mp_units::Unit U, typename Rep, typename Scalar>
    requires std::is_arithmetic_v<Scalar>
  [[nodiscard]] constexpr auto
  operator*(BasicQuantity<U, Rep> lhs, Scalar s) noexcept
  {
    return detail::wrap_mp_quantity(lhs.unwrap() * s);
  }

  template <typename Scalar, ::mp_units::Unit U, typename Rep>
    requires std::is_arithmetic_v<Scalar>
  [[nodiscard]] constexpr auto
  operator*(Scalar s, BasicQuantity<U, Rep> rhs) noexcept
  {
    return detail::wrap_mp_quantity(s * rhs.unwrap());
  }

  template <::mp_units::Unit U, typename Rep, typename Scalar>
    requires std::is_arithmetic_v<Scalar>
  [[nodiscard]] constexpr auto
  operator/(BasicQuantity<U, Rep> lhs, Scalar s) noexcept
  {
    return detail::wrap_mp_quantity(lhs.unwrap() / s);
  }

  template <typename Scalar, ::mp_units::Unit U, typename Rep>
    requires std::is_arithmetic_v<Scalar>
  [[nodiscard]] constexpr auto
  operator/(Scalar s, BasicQuantity<U, Rep> rhs) noexcept
  {
    return detail::wrap_mp_quantity(s / rhs.unwrap());
  }

  // Trap 5: Comparing incompatible dimensions or kinds.
  template <::mp_units::Unit U1,
            typename Rep1,
            ::mp_units::Unit U2,
            typename Rep2>
  [[nodiscard]] constexpr bool
  operator==(BasicQuantity<U1, Rep1> lhs, BasicQuantity<U2, Rep2> rhs) noexcept
  {
    if constexpr (detail::kinds_compatible(U1{}, U2{}) &&
                  requires { lhs.unwrap() == rhs.unwrap(); }) {
      return lhs.unwrap() == rhs.unwrap();
    } else {
      static_assert(
        !sizeof(U2),
        "Cannot compare Quantities with incompatible physical dimensions or "
        "kinds.");
      return false;
    }
  }

  template <::mp_units::Unit U1,
            typename Rep1,
            ::mp_units::Unit U2,
            typename Rep2>
  [[nodiscard]] constexpr auto
  operator<=>(BasicQuantity<U1, Rep1> lhs, BasicQuantity<U2, Rep2> rhs) noexcept
  {
    if constexpr (detail::kinds_compatible(U1{}, U2{}) &&
                  requires { lhs.unwrap() <=> rhs.unwrap(); }) {
      return lhs.unwrap() <=> rhs.unwrap();
    } else {
      static_assert(
        !sizeof(U2),
        "Cannot order Quantities with incompatible physical dimensions or "
        "kinds.");
      return std::partial_ordering::unordered;
    }
  }

  // Value-parameterized alias aligned with mp_units::quantity<U, Rep>.
  template <::mp_units::Unit auto U, typename Rep = double>
  using Quantity = BasicQuantity<std::remove_cvref_t<decltype(U)>, Rep>;

  // ======================================================================
  // Typed boundary firewall helpers for explicit raw-number conversion at
  // legacy / external package seams (e.g., LArSoft cm, Geant4 mm/MeV).
  // ======================================================================

  template <::mp_units::Unit auto SourceUnit, typename Rep>
    requires std::is_arithmetic_v<Rep>
  [[nodiscard]] constexpr auto
  from_raw(Rep value) noexcept
  {
    using U = std::remove_cvref_t<decltype(SourceUnit)>;
    return BasicQuantity<U, Rep>{value * SourceUnit};
  }

  template <::mp_units::Unit auto TargetUnit,
            ::mp_units::Unit auto SourceUnit,
            typename Rep>
    requires std::is_arithmetic_v<Rep>
  [[nodiscard]] constexpr auto
  from_raw_in(Rep value) noexcept
  {
    return from_raw<SourceUnit>(value).in(TargetUnit);
  }

  template <::mp_units::Unit auto TargetUnit, ::mp_units::Unit U, typename Rep>
  [[nodiscard]] constexpr auto
  to_raw(BasicQuantity<U, Rep> const& q) noexcept
  {
    return q.numerical_value_in(TargetUnit);
  }

  // ======================================================================
  // Explicit kind bridges for intrinsic physical equivalences:
  //   decay_kind(q) and kind_cast<TargetUnit>(q)
  //
  // Strip or rebind specialized mp-units quantity kinds (e.g., CrossSection
  // 'nb' <-> geometric Area 'cm^2', angular_measure 'deg'/'rad' <->
  // dimensionless 'one', activity 'Bq' <-> frequency 'Hz', absorbed_dose 'Gy'
  // <-> specific energy 'J/kg') ONLY when source and target share the exact
  // same underlying canonical reference unit in mp-units.
  //
  // Independent detector base dimensions (e.g., uncalibrated ADC counts) do
  // NOT share a canonical reference unit with mV or MeV and are rejected at
  // compile time.
  // ======================================================================

  template <::mp_units::Unit U, typename Rep>
  [[nodiscard]] constexpr auto
  decay_kind(BasicQuantity<U, Rep> const& q) noexcept
  {
    constexpr auto canon = ::mp_units::get_canonical_unit(U{});
    // Keep canon.mag attached to the compile-time unit type rather than scaling
    // the runtime Rep into canon.reference_unit so extreme-scale float
    // quantities (e.g., Quantity<fb, float> at 10^-43 m^2) never underflow or
    // overflow when their specialized kind tag is stripped.
    constexpr auto unmarked_unit = canon.mag * canon.reference_unit;
    using UnmarkedU = std::remove_cvref_t<decltype(unmarked_unit)>;
    return BasicQuantity<UnmarkedU, Rep>{q.unwrap().numerical_value_in(U{}) *
                                         unmarked_unit};
  }

  template <::mp_units::Unit auto TargetUnit, ::mp_units::Unit U, typename Rep>
  [[nodiscard]] constexpr auto
  kind_cast(BasicQuantity<U, Rep> const& q) noexcept
  {
    constexpr auto src_canon = ::mp_units::get_canonical_unit(U{});
    constexpr auto dst_canon = ::mp_units::get_canonical_unit(TargetUnit);
    using TargetU = std::remove_cvref_t<decltype(TargetUnit)>;
    if constexpr (src_canon.reference_unit == dst_canon.reference_unit) {
      // Convert between unmarked canonical-scaled units first so mp-units
      // evaluates exact symbolic magnitude ratios (such as pi/180 or 10^-33)
      // and enforces value-preserving Rep rules across sibling kinds (such as
      // Bq -> Hz) that mp-units would not convert directly.
      auto const unmarked = decay_kind(q).unwrap();
      constexpr auto unmarked_dst = dst_canon.mag * dst_canon.reference_unit;
      if constexpr (requires { unmarked.in(unmarked_dst); }) {
        auto const scaled = unmarked.in(unmarked_dst);
        using ResRep = typename decltype(scaled)::rep;
        return BasicQuantity<TargetU, ResRep>{
          scaled.numerical_value_in(unmarked_dst) * TargetUnit};
      } else {
        static_assert(
          !sizeof(U),
          "Cannot kind_cast Quantity: conversion between source and target "
          "units is not value-preserving for this representation.");
        return BasicQuantity<TargetU, Rep>{};
      }
    } else {
      static_assert(
        !sizeof(U),
        "Cannot kind_cast Quantity: source and target do not share the same "
        "underlying physical dimension (use an explicit calibration factor for "
        "independent base dimensions such as ADC counts).");
      return BasicQuantity<TargetU, Rep>{};
    }
  }

} // namespace fhicl4

#endif /* fhiclcpp4_mp_units_Quantity_h */

// Local Variables:
// mode: c++
// End:
