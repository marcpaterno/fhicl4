#include "fhiclcpp4/unit_system.h"

#include "fhiclcpp4/exception.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>

using namespace fhicl4;

namespace {

  dimension_vec
  energy_dim()
  {
    return dimension_vec{{{"g", 1}, {"m", 2}, {"s", -2}}};
  }

  dimension_vec
  voltage_dim()
  {
    return dimension_vec{{{"g", 1}, {"m", 2}, {"s", -3}, {"A", -1}}};
  }

  dimension_vec
  cross_section_dim()
  {
    return dimension_vec::base("kind_cross_section");
  }

  unit_system
  make_hep_catalog(bool prefer_gev = false)
  {
    unit_system sys;
    // Base display units
    sys.register_base_dimension("m", "mm", {1.0, -3});
    sys.register_base_dimension("s", "ns", {1.0, -9});
    sys.register_base_dimension("g", "g", {1.0, 0});
    sys.register_base_dimension("A", "A", {1.0, 0});
    sys.register_base_dimension("ADC", "ADC", {1.0, 0});
    sys.register_base_dimension("kind_cross_section", "nb", {1.0, -37});

    // Preferred canonical display units
    sys.register_preferred_unit("mm", {1.0, -3}, dimension_vec::base("m"));
    sys.register_preferred_unit("ns", {1.0, -9}, dimension_vec::base("s"));
    sys.register_preferred_unit("nb", {1.0, -37}, cross_section_dim());
    sys.register_preferred_unit("V", {1.0, 3}, voltage_dim());
    if (prefer_gev) {
      sys.register_preferred_unit("GeV", {1.602176634, -7}, energy_dim());
    } else {
      sys.register_preferred_unit("MeV", {1.602176634, -10}, energy_dim());
    }

    // Explicit allowlisted unit symbols (no automatic SI prefix synthesis)
    sys.register_unit("m", {1.0, 0}, dimension_vec::base("m"));
    sys.register_unit("cm", {1.0, -2}, dimension_vec::base("m"));
    sys.register_unit("mm", {1.0, -3}, dimension_vec::base("m"));
    sys.register_unit("in", {2.54, -2}, dimension_vec::base("m"));
    sys.register_unit("s", {1.0, 0}, dimension_vec::base("s"));
    sys.register_unit("ns", {1.0, -9}, dimension_vec::base("s"));
    sys.register_unit("eV", {1.602176634, -16}, energy_dim());
    sys.register_unit("keV", {1.602176634, -13}, energy_dim());
    sys.register_unit("MeV", {1.602176634, -10}, energy_dim());
    sys.register_unit("GeV", {1.602176634, -7}, energy_dim());
    sys.register_unit("nb", {1.0, -37}, cross_section_dim());
    sys.register_unit("pb", {1.0, -40}, cross_section_dim());
    sys.register_unit("fb", {1.0, -43}, cross_section_dim());
    sys.register_unit("V", {1.0, 3}, voltage_dim());
    sys.register_unit("mV", {1.0, 0}, voltage_dim());
    sys.register_unit("ADC", {1.0, 0}, dimension_vec::base("ADC"));
    return sys;
  }

} // namespace

TEST_CASE("dimension_vec normalizes, multiplies, divides, and exponentiates")
{
  dimension_vec const empty;
  CHECK(empty.empty());

  dimension_vec const len = dimension_vec::base("m");
  dimension_vec const time = dimension_vec::base("s");
  dimension_vec const speed = len / time;
  REQUIRE(speed.terms().size() == 2);
  CHECK(speed.terms()[0] == dimension_term{"m", 1});
  CHECK(speed.terms()[1] == dimension_term{"s", -1});

  CHECK((speed * time) == len);
  CHECK((len / len).empty());
  CHECK(len.pow(0).empty());
  CHECK(len.pow(2) == (len * len));
  CHECK(len.pow(-3).terms() == std::vector<dimension_term>{{"m", -3}});

  // Duplicate and zero terms normalize cleanly.
  dimension_vec const merged{
    {{"s", -1}, {"m", 1}, {"s", -1}, {"kg", 0}, {"m", 1}}};
  CHECK(merged == (len.pow(2) / time.pow(2)));
}

TEST_CASE("scaled_number preserves exact base-10 arithmetic across scales")
{
  scaled_number const mm{1.0, -3};
  scaled_number const inch{2.54, -2};
  scaled_number const sum =
    (scaled_number{5.0, 0} * mm) + (scaled_number{3.0, 0} * inch);
  CHECK((sum / mm).to_double() == 81.2);

  // Bit-exact decimal and SI prefix scaling.
  scaled_number const five_point_four_mm = scaled_number{5.4, 0} * mm;
  CHECK((five_point_four_mm / mm).to_double() == 5.4);

  scaled_number const kev{1.602176634, -13};
  scaled_number const mev{1.602176634, -10};
  scaled_number const gev{1.602176634, -7};
  CHECK(((scaled_number{500.0, 0} * kev) / mev).to_double() == 0.5);
  CHECK(((scaled_number{500.0, 0} * kev) / gev).to_double() == 0.0005);

  scaled_number const pb{1.0, -40};
  scaled_number const nb{1.0, -37};
  CHECK(((scaled_number{6500.0, 0} * pb) / nb).to_double() == 6.5);

  // Extreme exponent gap addition does not overflow.
  scaled_number const huge{1.0, 200};
  scaled_number const tiny{1.0, -200};
  CHECK((huge + tiny).to_double() == 1e200);

  // Zero and negative power error handling.
  CHECK((scaled_number{0.0, 0}.negate().to_double()) == 0.0);
  CHECK(scaled_number{0.0, 0}.pow(0).to_double() == 1.0);
  CHECK(scaled_number{0.0, 0}.pow(3).to_double() == 0.0);
  CHECK_THROWS_AS((scaled_number{1.0, 0} / scaled_number{0.0, 0}),
                  fhicl4::exception);
  CHECK_THROWS_AS((scaled_number{0.0, 0}.pow(-1)), fhicl4::exception);
}

TEST_CASE("unit_system supports explicit registration, read-only inspection, "
          "and conflict rejection")
{
  unit_system const empty;
  CHECK(empty.empty());
  CHECK_FALSE(empty.lookup("mm").has_value());
  CHECK(empty.base_display_units().empty());
  CHECK(empty.preferred_units().empty());
  CHECK(empty.units().empty());

  auto sys = make_hep_catalog(false);
  CHECK_FALSE(sys.empty());
  CHECK(sys.base_display_units().contains("m"));
  CHECK(sys.preferred_units().contains(energy_dim()));
  CHECK(sys.preferred_units().at(energy_dim()).symbol == "MeV");
  CHECK(sys.units().size() == 16);

  // Explicit lookup only: no automatic SI prefix synthesis.
  auto const mm = sys.lookup("mm");
  REQUIRE(mm.has_value());
  CHECK(mm->dim == dimension_vec::base("m"));
  CHECK(mm->scale == scaled_number{1.0, -3});
  CHECK_FALSE(sys.lookup("qs").has_value());
  CHECK_FALSE(sys.lookup("km").has_value());
  CHECK_FALSE(sys.lookup("TeV").has_value());

  // Idempotent re-registration succeeds.
  CHECK_NOTHROW(
    sys.register_preferred_unit("MeV", {1.602176634, -10}, energy_dim()));
  CHECK_NOTHROW(sys.register_unit("mm", {1.0, -3}, dimension_vec::base("m")));

  // Conflicting preferred unit for same dimension_vec is rejected.
  CHECK_THROWS_AS(
    sys.register_preferred_unit("GeV", {1.602176634, -7}, energy_dim()),
    fhicl4::exception);
  CHECK_THROWS_AS(sys.register_preferred_unit("MeV", {2.0, -10}, energy_dim()),
                  fhicl4::exception);

  // Dimensionless preferred unit is rejected.
  CHECK_THROWS_AS(sys.register_preferred_unit("rad", {1.0, 0}, dimension_vec{}),
                  fhicl4::exception);

  // Conflicting unit definition or invalid scale is rejected.
  CHECK_THROWS_AS(sys.register_unit("mm", {1.0, -2}, dimension_vec::base("m")),
                  fhicl4::exception);
  CHECK_THROWS_AS(sys.register_unit("mm", {1.0, -3}, dimension_vec::base("s")),
                  fhicl4::exception);
  CHECK_THROWS_AS(sys.register_unit("", {1.0, 0}, dimension_vec::base("m")),
                  fhicl4::exception);
  CHECK_THROWS_AS(sys.register_unit("bad", {0.0, 0}, dimension_vec::base("m")),
                  fhicl4::exception);
  CHECK_THROWS_AS(sys.register_unit("neg", {-1.0, 0}, dimension_vec::base("m")),
                  fhicl4::exception);
  CHECK_THROWS_AS(
    sys.register_unit("nanu",
                      {std::numeric_limits<double>::quiet_NaN(), 0},
                      dimension_vec::base("m")),
    fhicl4::exception);

  // empty() reflects base/preferred registrations as well as unit symbols.
  unit_system base_only;
  base_only.register_base_dimension("m", "mm", {1.0, -3});
  CHECK_FALSE(base_only.empty());
}

TEST_CASE("Two-tier canonical formatting handles preferred, inverse, mixed "
          "SI+custom, and Tier 2 composed dimensions")
{
  auto const mev_sys = make_hep_catalog(false);
  auto const gev_sys = make_hep_catalog(true);

  auto const kev = *mev_sys.lookup("keV");
  auto const five_hundred_kev = scaled_number{500.0, 0} * kev.scale;

  // Tier 1 exact preferred match: MeV vs GeV.
  CHECK(mev_sys.format_quantity(five_hundred_kev, kev.dim) == "0.5 MeV");
  CHECK(gev_sys.format_quantity(five_hundred_kev, kev.dim) == "0.0005 GeV");

  // Tier 1 exact inverse match: 100 fb^-1 via 1/nb.
  auto const fb = *mev_sys.lookup("fb");
  auto const inv_lumi_mag = scaled_number{100.0, 0} * fb.scale.pow(-1);
  auto const inv_lumi_dim = fb.dim.pow(-1);
  CHECK(mev_sys.format_dimension(inv_lumi_dim) == "1/nb");
  CHECK(mev_sys.format_quantity(inv_lumi_mag, inv_lumi_dim) ==
        "100000000 1/nb");

  // Tier 1b mixed SI + custom dimension ratio: 0.25 mV/ADC -> 0.00025 V/ADC.
  auto const mv = *mev_sys.lookup("mV");
  auto const adc = *mev_sys.lookup("ADC");
  auto const gain_mag = scaled_number{0.25, 0} * (mv.scale / adc.scale);
  auto const gain_dim = mv.dim / adc.dim;
  CHECK(mev_sys.format_dimension(gain_dim) == "V/ADC");
  CHECK(mev_sys.format_quantity(gain_mag, gain_dim) == "0.00025 V/ADC");

  // Inverse mixed SI + custom ratio: 4000 ADC/V.
  auto const inv_gain_mag = scaled_number{4.0, 0} * (adc.scale / mv.scale);
  auto const inv_gain_dim = adc.dim / mv.dim;
  CHECK(mev_sys.format_dimension(inv_gain_dim) == "ADC/V");
  CHECK(mev_sys.format_quantity(inv_gain_mag, inv_gain_dim) == "4000 ADC/V");

  // Tier 2 composed base display units: 10 mm^2 and 1/mm^3.
  auto const mm = *mev_sys.lookup("mm");
  auto const area_mag = scaled_number{10.0, 0} * mm.scale.pow(2);
  auto const area_dim = mm.dim.pow(2);
  CHECK(mev_sys.format_dimension(area_dim) == "mm^2");
  CHECK(mev_sys.format_quantity(area_mag, area_dim) == "10 mm^2");

  auto const density_mag = scaled_number{1.0, 0} * mm.scale.pow(-3);
  auto const density_dim = mm.dim.pow(-3);
  CHECK(mev_sys.format_dimension(density_dim) == "1/mm^3");
  CHECK(mev_sys.format_quantity(density_mag, density_dim) == "1 1/mm^3");

  // Multi-term denominator parenthesization in Tier 2.
  dimension_vec const weird{{{"m", 1}, {"s", -2}, {"A", -1}}};
  CHECK(mev_sys.format_dimension(weird) == "mm/(A*ns^2)");

  // make_quantity populates canonical_text deterministically.
  auto const q = mev_sys.make_quantity(five_hundred_kev, kev.dim);
  CHECK(q.canonical_text == "0.5 MeV");
  CHECK(q.dim == energy_dim());

  // Dimensionless formatting.
  CHECK(mev_sys.format_dimension(dimension_vec{}) == "1");
  CHECK(mev_sys.format_quantity({-0.0, 0}, dimension_vec{}) == "0");
}
