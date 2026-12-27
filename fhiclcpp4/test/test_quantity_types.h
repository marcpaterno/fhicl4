#ifndef fhiclcpp4_test_test_quantity_types_h
#define fhiclcpp4_test_test_quantity_types_h

// Test-only non-mp-units quantity types specializing fhicl4::value_codec<T>.

#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/unit_system.h"
#include "fhiclcpp4/value_codec.h"

#include <any>
#include <string>
#include <string_view>

namespace fhicl4_test {

  struct TestLength {
    double mm{0.0};
    bool operator==(TestLength const&) const = default;
  };

  struct TestTime {
    double ns{0.0};
    bool operator==(TestTime const&) const = default;
  };

  struct TestEnergy {
    double mev{0.0};
    bool operator==(TestEnergy const&) const = default;
  };

  inline double
  decode_test_quantity(std::any const& a,
                       fhicl4::dimension_vec const& expected_dim,
                       fhicl4::scaled_number const unit_scale,
                       std::string_view const label)
  {
    if (fhicl4::is_bare_zero(a)) {
      return 0.0;
    }
    auto const* qv = fhicl4::as_quantity(a);
    if (!qv) {
      throw fhicl4::exception(fhicl4::type_mismatch, "expected ")
        << label << " quantity, got " << fhicl4::describe_value(a);
    }
    if (qv->dim != expected_dim) {
      throw fhicl4::exception(fhicl4::type_mismatch,
                              "dimensional mismatch for ")
        << label << ": got " << qv->canonical_text;
    }
    return (qv->mag / unit_scale).to_double();
  }

} // namespace fhicl4_test

template <>
struct fhicl4::value_codec<fhicl4_test::TestLength> {
  static std::string
  type_name()
  {
    return "Length";
  }

  static fhicl4::quantity_value
  encode(fhicl4_test::TestLength const& v)
  {
    return fhicl4::quantity_value{{v.mm, -3},
                                  fhicl4::dimension_vec::base("m"),
                                  fhicl4::format_canonical_number(v.mm) +
                                    " mm"};
  }

  static void
  decode(std::any const& a, fhicl4_test::TestLength& out)
  {
    out = fhicl4_test::TestLength{fhicl4_test::decode_test_quantity(
      a, fhicl4::dimension_vec::base("m"), {1.0, -3}, "Length")};
  }
};

template <>
struct fhicl4::value_codec<fhicl4_test::TestTime> {
  static std::string
  type_name()
  {
    return "Time";
  }

  static fhicl4::quantity_value
  encode(fhicl4_test::TestTime const& v)
  {
    return fhicl4::quantity_value{{v.ns, -9},
                                  fhicl4::dimension_vec::base("s"),
                                  fhicl4::format_canonical_number(v.ns) +
                                    " ns"};
  }

  static void
  decode(std::any const& a, fhicl4_test::TestTime& out)
  {
    out = fhicl4_test::TestTime{fhicl4_test::decode_test_quantity(
      a, fhicl4::dimension_vec::base("s"), {1.0, -9}, "Time")};
  }
};

template <>
struct fhicl4::value_codec<fhicl4_test::TestEnergy> {
  static fhicl4::dimension_vec
  dim()
  {
    return fhicl4::dimension_vec{{{"g", 1}, {"m", 2}, {"s", -2}}};
  }

  static std::string
  type_name()
  {
    return "Energy";
  }

  static fhicl4::quantity_value
  encode(fhicl4_test::TestEnergy const& v)
  {
    fhicl4::scaled_number const mev_scale{1.602176634, -10};
    return fhicl4::quantity_value{fhicl4::scaled_number{v.mev, 0} * mev_scale,
                                  dim(),
                                  fhicl4::format_canonical_number(v.mev) +
                                    " MeV"};
  }

  static void
  decode(std::any const& a, fhicl4_test::TestEnergy& out)
  {
    out = fhicl4_test::TestEnergy{fhicl4_test::decode_test_quantity(
      a, dim(), {1.602176634, -10}, "Energy")};
  }
};

#endif /* fhiclcpp4_test_test_quantity_types_h */
