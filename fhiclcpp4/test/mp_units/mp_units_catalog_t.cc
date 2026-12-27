#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/mp_units/catalog.h"
#include "fhiclcpp4/mp_units/detail/extract.h"
#include "fhiclcpp4/test/mp_units/test_mp_units_catalog.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <string>

using namespace fhicl4;
using namespace fhicl4_mp_test;

// Compile-time checks proving consteval find_exp10 and extract_root_scale
// work cleanly across standard and extreme-scale units without pack expansion.
static_assert(detail::find_exp10(mm) == -3);
static_assert(detail::find_exp10(cm) == -2);
static_assert(detail::find_exp10(m) == 0);
static_assert(detail::find_exp10(ns) == -9);
static_assert(detail::find_exp10(s) == 0);
static_assert(detail::find_exp10(kg) == 3);
static_assert(detail::find_exp10(inch) == -2);
static_assert(detail::find_exp10(MeV) == -10);
static_assert(detail::find_exp10(GeV) == -7);
static_assert(detail::find_exp10(V) == 3);
static_assert(detail::find_exp10(fb) == -43);
static_assert(detail::find_exp10(inv_fb) == 43);

static_assert(detail::extract_root_scale(mm).factor == 1.0);
static_assert(detail::extract_root_scale(mm).exp10 == -3);
static_assert(detail::extract_root_scale(fb).factor == 1.0);
static_assert(detail::extract_root_scale(fb).exp10 == -43);
static_assert(detail::extract_root_scale(inv_fb).factor == 1.0);
static_assert(detail::extract_root_scale(inv_fb).exp10 == 43);
static_assert(detail::extract_root_scale(inch).exp10 == -2);
static_assert(detail::extract_root_scale(inch).factor > 2.5399999999 &&
              detail::extract_root_scale(inch).factor < 2.5400000001);

TEST_CASE("mp-units catalog builder supports MeV vs GeV and MeV/c vs GeV/c "
          "preferred canonical units")
{
  std::string const doc = R"(
    energy: 500 keV
    momentum: 1.5 GeV/c
    voltage: 250 mV
    length: 5 * mm + 3 * in
    delay: 2 s
  )";

  auto const ps_mev = ParameterSet::make(doc, mev_catalog());
  auto const ps_gev = ParameterSet::make(doc, gev_catalog());
  auto const ps_sec = ParameterSet::make(doc, second_preferred_catalog());

  CHECK(ps_mev.to_string().contains("energy:0.5 MeV"));
  CHECK(ps_mev.to_string().contains("momentum:1500 MeV/c"));
  CHECK(ps_mev.to_string().contains("voltage:0.25 V"));
  CHECK(ps_mev.to_string().contains("length:81.2 mm"));
  CHECK(ps_mev.to_string().contains("delay:2000000000 ns"));

  CHECK(ps_gev.to_string().contains("energy:0.0005 GeV"));
  CHECK(ps_gev.to_string().contains("momentum:1.5 GeV/c"));
  CHECK(ps_gev.to_string().contains("voltage:0.25 V"));
  CHECK(ps_gev.to_string().contains("length:81.2 mm"));
  CHECK(ps_gev.to_string().contains("delay:2000000000 ns"));

  CHECK(ps_sec.to_string().contains("delay:2 s"));

  // Preferred canonical display unit in inches (in).
  auto const inch_sys = make_unit_system(
    preferred_units<inch, s, GeV, GeV / c, V>{},
    allowed_units<mm, cm, m, inch, ns, s, keV, MeV, GeV, c, V, mV>{});
  auto const ps_in = ParameterSet::make("length: 25.4 mm", inch_sys);
  CHECK(ps_in.to_string().contains("length:1 in"));

  // Explicit allowlist rejects unregistered SI prefixes (e.g., quectoseconds).
  CHECK_THROWS_AS(ParameterSet::make("bad: 7 qs", mev_catalog()),
                  fhicl4::exception);
}

TEST_CASE("mp-units catalog supports explicit aliases and declarative text "
          "round-trip")
{
  unit_system sys = mev_catalog();
  register_unit_alias<::mp_units::si::micro<::mp_units::si::gram>>(sys, "ug");

  REQUIRE(sys.lookup("ug").has_value());
  CHECK(sys.lookup("ug")->scale == scaled_number{1.0, -6});
  CHECK(sys.lookup("ug")->dim == dimension_vec::base("g"));

  // Compound preferred display symbols like MeV/c are preferred units without
  // polluting the atomic unit lookup table.
  CHECK_FALSE(sys.lookup("MeV/c").has_value());
  CHECK(sys.lookup("MeV").has_value());
  CHECK(sys.lookup("c").has_value());
  CHECK(sys.lookup("in").has_value());

  std::string const text = sys.to_declarative_text();
  unit_system const reloaded = unit_system::from_declarative_text(text);
  CHECK_NOTHROW(sys.verify_matches(reloaded));
  CHECK_NOTHROW(reloaded.verify_matches(sys));
}

TEST_CASE("mp-units catalog isolates specialized physics kinds (Area vs "
          "CrossSection, angles, activity vs frequency, absorbed dose)")
{
  auto const& sys = mev_catalog();

  auto const ps = ParameterSet::make(R"(
    BEGIN_PROLOG
      pad_w: 5 mm
      pad_h: 2 mm
    END_PROLOG
    pad_area: @local::pad_w * @local::pad_h
    sigma_nb: 6.5 nb
    sigma_pb: 6500 pb
    lumi: 100 fb^-1
    expected_events: 6.5 nb * 100 fb^-1
    sigma_sq: (2 nb)^2
    angle: 180 deg
    rate_hz: 1.5 kHz
    rate_bq: 2.5 kBq
    dose: 250 mGy
    adc_pedestal: 400 ADC
    adc_gain: 0.25 mV/ADC
  )",
                                     sys);

  std::string const compact = ps.to_string();
  CHECK(compact.contains("pad_area:10 mm^2"));
  CHECK(compact.contains("sigma_nb:6.5 nb"));
  CHECK(compact.contains("sigma_pb:6.5 nb"));
  CHECK(compact.contains("lumi:100000000 1/nb"));
  CHECK(compact.contains("expected_events:6.5e8"));
  CHECK(compact.contains("sigma_sq:4 nb^2"));
  CHECK(compact.contains("rate_hz:1500 Hz"));
  CHECK(compact.contains("rate_bq:2500 Bq"));
  CHECK(compact.contains("dose:0.25 Gy"));
  CHECK(compact.contains("adc_pedestal:400 ADC"));
  CHECK(compact.contains("adc_gain:0.00025 V/ADC"));
  CHECK(ps.get<double>("expected_events") == Catch::Approx(6.5e8));

  // Equivalent cross-section expressions produce identical ParameterSetID.
  auto const ps_a = ParameterSet::make("sigma: 6.5 nb", sys);
  auto const ps_b = ParameterSet::make("sigma: 6500 pb", sys);
  CHECK(ps_a.id() == ps_b.id());

  // Parse-time rejection when mixing incompatible kinds of the same underlying
  // dimension.
  for (auto const* bad_doc : {"bad: 10 mm^2 + 6.5 nb",
                              "bad: 6.5 nb - 10 mm^2",
                              "bad: 1 fb^-1 + 1 mm^-2",
                              "bad: 1 rad + 1",
                              "bad: 50 Bq + 50 Hz",
                              "bad: 50 Bq + 50 / s",
                              "bad: 1 Gy + 1 J / kg"}) {
    CAPTURE(bad_doc);
    CHECK_THROWS_AS(ParameterSet::make(bad_doc, sys), fhicl4::exception);
  }
}
