#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/mp_units/mp_units.h"
#include "fhiclcpp4/test/mp_units/test_mp_units_catalog.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/Tuple.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_predicate.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

using namespace fhicl4;
using namespace fhicl4_mp_test;

namespace {

  auto
  is_type_mismatch()
  {
    return Catch::Matchers::Predicate<fhicl4::exception>(
      [](auto const& e) { return e.categoryCode() == type_mismatch; });
  }

  struct SubConfig {
    Atom<Energy> threshold{Name{"threshold"}};
    Atom<Length> margin{Name{"margin"}, 2.5 * mm};
  };

  struct DetectorConfig {
    Atom<Length> pitch{Name{"pitch"}};
    Atom<Time> gate{Name{"gate"}, 10.0 * ns};
    OptionalAtom<Energy> opt_energy{Name{"opt_energy"}};
    Sequence<Time> windows{Name{"windows"}};
    Sequence<Length, 2> bounds{Name{"bounds"}, {1.0 * mm, 5.0 * mm}};
    Tuple<Length, Time, int> trigger{Name{"trigger"}, {3.0 * mm, 4.0 * ns, 2}};
    Table<SubConfig> sub{Name{"sub"}};
  };

  struct ExtremeFloatConfig {
    Atom<CrossSectionFb> tiny_xsec{Name{"tiny_xsec"}};
    Atom<CrossSectionFb> normal_xsec{Name{"normal_xsec"}, 12.5f * fb};
    Atom<InvLumiFb> integrated_lumi{Name{"integrated_lumi"}};
  };

  struct IntLengthConfig {
    Atom<Quantity<mm, int>> steps{Name{"steps"}};
  };

  struct LengthOnlyConfig {
    Atom<Length> pitch{Name{"pitch"}};
  };

  struct DoubleConfig {
    Atom<double> value{Name{"value"}};
  };

  struct IntConfig {
    Atom<int> value{Name{"value"}};
  };

  // Simulated legacy function that accepts a typed Length (so callers must go
  // through from_larsoft_length at the raw-cm boundary).
  double
  compute_pitch_in_mm(Length const len)
  {
    return len.numerical_value_in(mm);
  }

} // namespace

TEST_CASE("Quantity facade operations, conversions, and comparisons work "
          "across compatible units and representations")
{
  Length const a{5.0 * mm};
  Quantity<cm> const b{2.0 * cm};
  Length const sum = a + b;
  CHECK(sum.numerical_value_in(mm) == Catch::Approx(25.0));
  CHECK(sum.in(cm).numerical_value_in(cm) == Catch::Approx(2.5));

  Length const diff = b - a;
  CHECK(diff.numerical_value_in(mm) == Catch::Approx(15.0));
  CHECK((-a).numerical_value_in(mm) == Catch::Approx(-5.0));
  CHECK((+a).numerical_value_in(mm) == Catch::Approx(5.0));
  CHECK(Length::zero().numerical_value_in(mm) == 0.0);

  // Mixed-unit comparisons (verifying no C++20/23 reversed-operator ambiguity).
  CHECK(Quantity<mm>{20.0 * mm} == b);
  CHECK(a != b);
  CHECK(a < b);
  CHECK(a <= b);
  CHECK(b > a);
  CHECK(b >= a);

  // Scalar and dimensional multiplication/division.
  auto const scaled = 3.0 * a;
  CHECK(scaled.numerical_value_in(mm) == Catch::Approx(15.0));
  CHECK((scaled / 3.0).numerical_value_in(mm) == Catch::Approx(5.0));

  Time const t{2.0 * s};
  auto const speed = (Quantity<m>{10.0 * m} / t).in(mm / s);
  CHECK(speed.numerical_value_in(mm / s) == Catch::Approx(5000.0));

  std::ostringstream os;
  os << a;
  CHECK(os.str() == "5 mm");
}

TEST_CASE("value_codec<Quantity<U, Rep>> integrates with ParameterSet and "
          "Typed configuration")
{
  // Programmatic ParameterSet::put / get round-trip.
  ParameterSet ps;
  ps.put("pitch", Length{5.4 * mm});
  ps.put("opt_energy", Energy{1.25 * MeV});
  ps.put("windows", std::vector<Time>{Time::zero(), Time{7.5 * ns}});
  ParameterSet sub;
  sub.put("threshold", Energy{0.5 * MeV});
  ps.put("sub", sub);

  CHECK(ps.get<Length>("pitch") == Length{5.4 * mm});
  CHECK(ps.get<Quantity<cm>>("pitch").numerical_value_in(cm) ==
        Catch::Approx(0.54));
  CHECK_THROWS_MATCHES(
    ps.get<double>("pitch"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    ps.get<int>("pitch"), fhicl4::exception, is_type_mismatch());

  Table<DetectorConfig> const loaded{ps};
  auto const& cfg = loaded();
  CHECK(cfg.pitch() == Length{5.4 * mm});
  CHECK(cfg.gate() == Time{10.0 * ns});
  REQUIRE(cfg.opt_energy().has_value());
  CHECK(cfg.opt_energy()->numerical_value_in(MeV) == Catch::Approx(1.25));
  CHECK(cfg.windows() == std::vector<Time>{Time::zero(), Time{7.5 * ns}});
  CHECK(cfg.bounds() == std::array<Length, 2>{1.0 * mm, 5.0 * mm});
  CHECK(cfg.trigger() == std::tuple<Length, Time, int>{3.0 * mm, 4.0 * ns, 2});
  CHECK(cfg.sub().threshold() == Energy{0.5 * MeV});
  CHECK(cfg.sub().margin() == Length{2.5 * mm});

  // Parsed FHiCL document including mixed units and bare literal zeros.
  auto const parsed = ParameterSet::make(R"(
    pitch: 5 * mm + 3 * in
    gate: 0
    opt_energy: 500 keV
    windows: [0, 0.0, -0, 0e0, 1.5 us]
    bounds: [0.0, 2 cm]
    trigger: [0, 25 ns, 9]
    sub: { threshold: 0.002 GeV }
  )",
                                         mev_catalog());

  Table<DetectorConfig> const from_doc{parsed};
  CHECK(from_doc().pitch().numerical_value_in(mm) == Catch::Approx(81.2));
  CHECK(from_doc().gate() == Time::zero());
  REQUIRE(from_doc().opt_energy().has_value());
  CHECK(from_doc().opt_energy()->numerical_value_in(MeV) == Catch::Approx(0.5));
  REQUIRE(from_doc().windows().size() == 5);
  CHECK(from_doc().windows()[0] == Time::zero());
  CHECK(from_doc().windows()[1] == Time::zero());
  CHECK(from_doc().windows()[2] == Time::zero());
  CHECK(from_doc().windows()[3] == Time::zero());
  CHECK(from_doc().windows()[4].numerical_value_in(ns) ==
        Catch::Approx(1500.0));
  CHECK(from_doc().bounds()[0] == Length::zero());
  CHECK(from_doc().bounds()[1].numerical_value_in(mm) == Catch::Approx(20.0));
  CHECK(std::get<0>(from_doc().trigger()) == Length::zero());
  CHECK(std::get<1>(from_doc().trigger()) == Time{25.0 * ns});
  CHECK(std::get<2>(from_doc().trigger()) == 9);
  CHECK(from_doc().sub().threshold().numerical_value_in(MeV) ==
        Catch::Approx(2.0));
}

TEST_CASE("print_allowed_configuration formats Quantity parameters with and "
          "without defaults")
{
  Table<DetectorConfig> const schema{Name{"detector"}};
  std::ostringstream oss;
  schema.print_allowed_configuration(oss);
  std::string const printed = oss.str();

  CHECK(printed.contains("pitch: <Quantity<mm>>"));
  CHECK(printed.contains("gate: 10 ns  # default"));
  CHECK(printed.contains("opt_energy: <Quantity<MeV>>"));
  CHECK(printed.contains("<Quantity<ns>>,"));
  CHECK(printed.contains("1 mm,  # default"));
  CHECK(printed.contains("5 mm  # default"));
  CHECK(printed.contains("3 mm,  # default"));
  CHECK(printed.contains("4 ns,  # default"));
  CHECK(printed.contains("threshold: <Quantity<MeV>>"));
  CHECK(printed.contains("margin: 2.5 mm  # default"));
}

TEST_CASE("value_codec<Quantity<U, Rep>> rejects non-zero bare numbers, wrong "
          "dimensions, strings, non-integral integers, and untyped reads")
{
  auto const& sys = mev_catalog();

  for (auto const* doc : {"pitch: 7",
                          "pitch: 3 + 4",
                          "pitch: 5 ns",
                          R"(pitch: "5 mm")",
                          R"(pitch: "0")",
                          "pitch: true",
                          "pitch: @nil"}) {
    CAPTURE(doc);
    auto const ps = ParameterSet::make(doc, sys);
    CHECK_THROWS_MATCHES(
      Table<LengthOnlyConfig>{ps}, fhicl4::exception, is_type_mismatch());
  }

  // Reject untyped double and int reads of a stored quantity.
  auto const qty_ps = ParameterSet::make("value: 5 mm", sys);
  CHECK_THROWS_MATCHES(
    Table<DoubleConfig>{qty_ps}, fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    Table<IntConfig>{qty_ps}, fhicl4::exception, is_type_mismatch());

  // Integer-backed Quantity accepts exact integers and rejects fractional
  // values.
  auto const int_ok = ParameterSet::make("steps: 2 cm", sys);
  Table<IntLengthConfig> const ok_tbl{int_ok};
  CHECK(ok_tbl().steps().numerical_value_in(mm) == 20);

  auto const int_bad = ParameterSet::make("steps: 2.5 mm", sys);
  CHECK_THROWS_MATCHES(
    Table<IntLengthConfig>{int_bad}, fhicl4::exception, is_type_mismatch());
}

TEST_CASE("Quantity<U, float> stores extreme-scale values in local unit U "
          "without base-unit underflow or overflow")
{
  auto const& sys = mev_catalog();

  // 0.001 fb = 1e-46 m^2, strictly below float min subnormal (~1.4e-45):
  // storing in base SI m^2 float would underflow to 0.0f.
  CHECK(static_cast<float>(1.0e-46) == 0.0f);
  CrossSectionFb const tiny{0.001f * fb};
  CHECK(tiny.numerical_value_in(fb) == 0.001f);

  // 250 fb^-1 = 2.5e45 m^-2, strictly above float max (~3.4e38):
  // storing in base SI m^-2 float would overflow to +inf.
  CHECK(std::isinf(static_cast<float>(2.5e45)));
  InvLumiFb const lumi{250.0f * inv_fb};
  CHECK(lumi.numerical_value_in(inv_fb) == 250.0f);

  // Round-trip through ParameterSet::put -> get.
  ParameterSet ps;
  ps.put("tiny_xsec", tiny);
  ps.put("integrated_lumi", lumi);
  CHECK(ps.get<CrossSectionFb>("tiny_xsec").numerical_value_in(fb) == 0.001f);
  CHECK(ps.get<InvLumiFb>("integrated_lumi").numerical_value_in(inv_fb) ==
        250.0f);

  // Round-trip through FHiCL document text and Typed configuration.
  auto const fcl_ps = ParameterSet::make(R"(
    tiny_xsec: 0.001 fb
    normal_xsec: 12.5 fb
    integrated_lumi: 250 fb^-1
  )",
                                         sys);
  Table<ExtremeFloatConfig> const loaded{fcl_ps};
  CHECK(loaded().tiny_xsec().numerical_value_in(fb) == 0.001f);
  CHECK(loaded().normal_xsec().numerical_value_in(fb) == 12.5f);
  CHECK(loaded().integrated_lumi().numerical_value_in(inv_fb) == 250.0f);

  // Re-serialize both tiny_xsec (fb) and integrated_lumi (1/fb) back to FHiCL
  // and re-parse through ParameterSet::make and Typed configuration.
  ParameterSet roundtrip_ps;
  roundtrip_ps.put("tiny_xsec", loaded().tiny_xsec());
  roundtrip_ps.put("normal_xsec", loaded().normal_xsec());
  roundtrip_ps.put("integrated_lumi", loaded().integrated_lumi());
  std::string const serialized = roundtrip_ps.to_string();
  CHECK(serialized.contains("0.001 fb"));
  CHECK(serialized.contains("250 / fb"));
  auto const reparsed = ParameterSet::make(serialized, sys);
  Table<ExtremeFloatConfig> const reloaded{reparsed};
  CHECK(reloaded().tiny_xsec().numerical_value_in(fb) == 0.001f);
  CHECK(reloaded().normal_xsec().numerical_value_in(fb) == 12.5f);
  CHECK(reloaded().integrated_lumi().numerical_value_in(inv_fb) == 250.0f);
}

TEST_CASE("Typed boundary firewall helpers convert raw legacy values "
          "explicitly at package boundaries")
{
  double constexpr legacy_larsoft_cm = 12.5;
  Length const typed_len = from_larsoft_length(legacy_larsoft_cm);
  CHECK(compute_pitch_in_mm(typed_len) == Catch::Approx(125.0));
  CHECK(to_larsoft_length(typed_len) == Catch::Approx(12.5));

  auto const direct = from_raw_in<mm, cm>(legacy_larsoft_cm);
  CHECK(direct == typed_len);
}
