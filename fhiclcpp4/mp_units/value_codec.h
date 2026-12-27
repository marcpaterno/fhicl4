#ifndef fhiclcpp4_mp_units_value_codec_h
#define fhiclcpp4_mp_units_value_codec_h

// ======================================================================
//
// fhicl4::value_codec specializations for mp_units::quantity<R, Rep> and
// fhicl4::Quantity<U, Rep> (BasicQuantity<U, Rep>).
//
// Uses libfhiclcpp4-anchored std::any inspection helpers so decoding is
// safe across -fvisibility=hidden shared-library boundaries (ADR 0005).
//
// ======================================================================

#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/mp_units/Quantity.h"
#include "fhiclcpp4/mp_units/detail/extract.h"
#include "fhiclcpp4/unit_system.h"
#include "fhiclcpp4/value_codec.h"

#include <any>
#include <charconv>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>

namespace fhicl4 {

  template <::mp_units::Reference auto R, typename Rep>
  struct value_codec<::mp_units::quantity<R, Rep>> {
    static constexpr auto target_unit = ::mp_units::get_unit(R);

    static std::string
    type_name()
    {
      std::string const sym = detail::canonical_unit_symbol(target_unit);
      if (sym.empty()) {
        return "Quantity<1>";
      }
      return "Quantity<" + sym + ">";
    }

    static quantity_value
    encode(::mp_units::quantity<R, Rep> const& val)
    {
      constexpr scaled_number target_scale =
        detail::extract_root_scale(target_unit);
      dimension_vec dim = detail::extract_dimension_vec(target_unit);
      double const local_val =
        static_cast<double>(val.numerical_value_in(target_unit));
      scaled_number const mag = scaled_number{local_val, 0} * target_scale;
      std::string text = format_rep(val.numerical_value_in(target_unit));
      if (!dim.empty()) {
        std::string const sym = detail::canonical_unit_symbol(target_unit);
        if (sym.starts_with("1/")) {
          // Emit FHiCL-parseable division syntax (e.g., "250 / fb") so
          // inverse-unit quantities round-trip cleanly through FHiCL documents.
          text += " / ";
          text += sym.substr(2);
        } else if (!sym.empty()) {
          text.push_back(' ');
          text += sym;
        }
      }
      return quantity_value{mag, std::move(dim), std::move(text)};
    }

    static void
    decode(std::any const& a, ::mp_units::quantity<R, Rep>& out)
    {
      dimension_vec const expected_dim =
        detail::extract_dimension_vec(target_unit);
      constexpr scaled_number target_scale =
        detail::extract_root_scale(target_unit);

      if (expected_dim.empty()) {
        if (auto const bare = as_bare_number(a)) {
          out =
            convert_rep((scaled_number{*bare, 0} / target_scale).to_double());
          return;
        }
        if (auto const* qv = as_quantity(a); qv && qv->dim.empty()) {
          out = convert_rep((qv->mag / target_scale).to_double());
          return;
        }
        throw exception(type_mismatch, "expected dimensionless quantity, got ")
          << describe_value(a);
      }

      if (is_bare_zero(a)) {
        out = ::mp_units::quantity<R, Rep>::zero();
        return;
      }

      auto const* qv = as_quantity(a);
      if (!qv) {
        if (as_bare_number(a).has_value()) {
          throw exception(type_mismatch, "unit required for non-zero ")
            << type_name() << "; got bare number " << describe_value(a);
        }
        throw exception(type_mismatch, "expected ")
          << type_name() << " quantity, got " << describe_value(a);
      }

      if (qv->dim != expected_dim) {
        throw exception(type_mismatch, "dimensional/kind mismatch for ")
          << type_name() << ": got " << qv->canonical_text;
      }

      double const numeric_in_target = (qv->mag / target_scale).to_double();
      out = convert_rep(numeric_in_target);
    }

  private:
    static std::string
    format_rep(Rep const val)
    {
      if constexpr (std::same_as<Rep, float>) {
        if (val == 0.0F) {
          return "0";
        }
        char buf[64];
        auto const [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), val);
        if (ec == std::errc{}) {
          return std::string{buf, ptr};
        }
      }
      return format_canonical_number(static_cast<double>(val));
    }

    static ::mp_units::quantity<R, Rep>
    convert_rep(double const val)
    {
      if constexpr (std::integral<Rep>) {
        bool in_range = std::isfinite(val) && std::trunc(val) == val;
        if (in_range) {
          if constexpr (sizeof(Rep) >= sizeof(std::int64_t)) {
            if constexpr (std::signed_integral<Rep>) {
              in_range =
                val >= -9223372036854775808.0 && val < 9223372036854775808.0;
            } else {
              in_range = val >= 0.0 && val < 18446744073709551616.0;
            }
          } else {
            in_range =
              val >= static_cast<double>(std::numeric_limits<Rep>::min()) &&
              val <= static_cast<double>(std::numeric_limits<Rep>::max());
          }
        }
        if (!in_range) {
          throw exception(type_mismatch, "non-integral or out-of-range value ")
            << val << " for integer-backed " << type_name();
        }
        return static_cast<Rep>(val) * R;
      } else {
        if (!std::isfinite(val)) {
          throw exception(type_mismatch, "non-finite quantity value for ")
            << type_name();
        }
        if (val < static_cast<double>(std::numeric_limits<Rep>::lowest()) ||
            val > static_cast<double>(std::numeric_limits<Rep>::max())) {
          throw exception(type_mismatch, "quantity value overflows ")
            << type_name() << " representation";
        }
        return static_cast<Rep>(val) * R;
      }
    }
  };

  template <::mp_units::Unit U, typename Rep>
  struct value_codec<BasicQuantity<U, Rep>> {
    using mp_codec = value_codec<::mp_units::quantity<U{}, Rep>>;

    static std::string
    type_name()
    {
      return mp_codec::type_name();
    }

    static quantity_value
    encode(BasicQuantity<U, Rep> const& val)
    {
      return mp_codec::encode(val.unwrap());
    }

    static void
    decode(std::any const& a, BasicQuantity<U, Rep>& out)
    {
      ::mp_units::quantity<U{}, Rep> tmp{};
      mp_codec::decode(a, tmp);
      out = BasicQuantity<U, Rep>{tmp};
    }
  };

} // namespace fhicl4

#endif /* fhiclcpp4_mp_units_value_codec_h */

// Local Variables:
// mode: c++
// End:
