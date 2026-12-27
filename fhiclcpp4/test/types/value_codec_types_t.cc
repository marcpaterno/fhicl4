#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/test/test_quantity_types.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/OptionalSequence.h"
#include "fhiclcpp4/types/OptionalTuple.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/Tuple.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_predicate.hpp>

#include <array>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

using namespace fhicl4;
using namespace fhicl4_test;

namespace {

  auto
  is_type_mismatch()
  {
    return Catch::Matchers::Predicate<fhicl4::exception>(
      [](auto const& e) { return e.categoryCode() == type_mismatch; });
  }

  struct SubConfig {
    Atom<TestEnergy> threshold{Name{"threshold"}};
    Atom<TestLength> margin{Name{"margin"}, TestLength{2.5}};
  };

  struct FullConfig {
    Atom<TestLength> pitch{Name{"pitch"}};
    Atom<TestTime> gate{Name{"gate"}, TestTime{10.0}};
    OptionalAtom<TestEnergy> opt_energy{Name{"opt_energy"}};
    Sequence<TestLength> offsets{Name{"offsets"}};
    Sequence<TestLength, 2> bounds{Name{"bounds"},
                                   {TestLength{1.0}, TestLength{5.0}}};
    OptionalSequence<TestTime> opt_times{Name{"opt_times"}};
    Tuple<TestLength, TestTime, int> window{
      Name{"window"},
      {TestLength{3.0}, TestTime{4.0}, 2}};
    OptionalTuple<TestLength, TestTime> opt_window{Name{"opt_window"}};
    Table<SubConfig> sub{Name{"sub"}};
  };

  struct BareOnlyConfig {
    Atom<TestLength> pitch{Name{"pitch"}};
  };

  struct DoubleConfig {
    Atom<double> value{Name{"value"}};
  };

  struct FloatConfig {
    Atom<float> value{Name{"value"}};
  };

  struct IntConfig {
    Atom<int> value{Name{"value"}};
  };

  struct BoolConfig {
    Atom<bool> value{Name{"value"}};
  };

  struct StringConfig {
    Atom<std::string> value{Name{"value"}};
  };

} // namespace

TEST_CASE("value_codec<T> integrates with Atom, OptionalAtom, Sequence, Tuple, "
          "and Table validation and retrieval")
{
  ParameterSet sub;
  sub.put("threshold", TestEnergy{0.5});

  ParameterSet ps;
  ps.put("pitch", TestLength{5.4});
  ps.put("opt_energy", TestEnergy{1.25});
  ps.put("offsets", std::vector<TestLength>{TestLength{0.0}, TestLength{12.5}});
  ps.put("opt_times", std::vector<TestTime>{TestTime{7.0}, TestTime{14.0}});
  ps.put("opt_window", std::tuple{TestLength{1.5}, TestTime{2.5}});
  ps.put("sub", sub);

  Table<FullConfig> const table{ps};
  auto const& cfg = table();
  CHECK(cfg.pitch() == TestLength{5.4});
  CHECK(cfg.gate() == TestTime{10.0});
  REQUIRE(cfg.opt_energy().has_value());
  CHECK(cfg.opt_energy()->mev == Catch::Approx(1.25).epsilon(1e-15));
  CHECK(cfg.offsets() ==
        std::vector<TestLength>{TestLength{0.0}, TestLength{12.5}});
  CHECK(cfg.bounds() ==
        std::array<TestLength, 2>{TestLength{1.0}, TestLength{5.0}});
  REQUIRE(cfg.opt_times().has_value());
  CHECK(*cfg.opt_times() ==
        std::vector<TestTime>{TestTime{7.0}, TestTime{14.0}});
  CHECK(cfg.window() == std::tuple{TestLength{3.0}, TestTime{4.0}, 2});
  REQUIRE(cfg.opt_window().has_value());
  CHECK(*cfg.opt_window() == std::tuple{TestLength{1.5}, TestTime{2.5}});
  CHECK(cfg.sub().threshold() == TestEnergy{0.5});
  CHECK(cfg.sub().margin() == TestLength{2.5});

  // Override defaulted values and omit optional parameters.
  ParameterSet ps2;
  ps2.put("pitch", 0); // bare zero accepted for typed quantity
  ps2.put("gate", TestTime{25.0});
  ps2.put("offsets", std::vector<int>{0, 0}); // bare zeros in sequence
  ps2.put("bounds",
          std::array<TestLength, 2>{TestLength{8.0}, TestLength{9.0}});
  ps2.put("window", std::tuple{0.0, TestTime{6.0}, 7});
  ps2.put("sub", sub);

  Table<FullConfig> const table2{ps2};
  auto const& cfg2 = table2();
  CHECK(cfg2.pitch() == TestLength{0.0});
  CHECK(cfg2.gate() == TestTime{25.0});
  CHECK_FALSE(cfg2.opt_energy().has_value());
  CHECK(cfg2.offsets() ==
        std::vector<TestLength>{TestLength{0.0}, TestLength{0.0}});
  CHECK(cfg2.bounds() ==
        std::array<TestLength, 2>{TestLength{8.0}, TestLength{9.0}});
  CHECK_FALSE(cfg2.opt_times().has_value());
  CHECK(cfg2.window() == std::tuple{TestLength{0.0}, TestTime{6.0}, 7});
  CHECK_FALSE(cfg2.opt_window().has_value());
}

TEST_CASE("print_allowed_configuration formats value_codec<T> parameters with "
          "and without defaults")
{
  Table<FullConfig> const schema{Name{"config"}};
  std::ostringstream oss;
  schema.print_allowed_configuration(oss);
  std::string const printed = oss.str();

  // Without defaults: uses value_codec<T>::type_name() wrapped in <...>.
  CHECK(printed.contains("pitch: <Length>"));
  CHECK(printed.contains("opt_energy: <Energy>"));
  CHECK(printed.contains("<Length>,\n"));
  CHECK(printed.contains("threshold: <Energy>"));

  // With defaults: uses canonical_text from value_codec<T>::encode().
  CHECK(printed.contains("gate: 10 ns  # default"));
  CHECK(printed.contains("1 mm,  # default"));
  CHECK(printed.contains("5 mm  # default"));
  CHECK(printed.contains("3 mm,  # default"));
  CHECK(printed.contains("4 ns,  # default"));
  CHECK(printed.contains("margin: 2.5 mm  # default"));
}

TEST_CASE("Typed configuration enforces strict type_mismatch on quantities "
          "and bare values")
{
  // Reject non-zero bare numbers, strings, @nil, and mismatched dimensions.
  for (auto const* doc :
       {"pitch: 7", R"(pitch: "5 mm")", R"(pitch: "0")", "pitch: @nil"}) {
    CAPTURE(doc);
    auto const ps = ParameterSet::make(doc);
    CHECK_THROWS_MATCHES(
      Table<BareOnlyConfig>{ps}, fhicl4::exception, is_type_mismatch());
  }

  ParameterSet wrong_dim;
  wrong_dim.put("pitch", TestTime{7.0});
  CHECK_THROWS_MATCHES(
    Table<BareOnlyConfig>{wrong_dim}, fhicl4::exception, is_type_mismatch());

  // Reject decoding a stored quantity into untyped
  // Atom<double/float/int/bool/string>.
  ParameterSet qty_ps;
  qty_ps.put("value", TestLength{5.0});
  CHECK_THROWS_MATCHES(
    Table<DoubleConfig>{qty_ps}, fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    Table<FloatConfig>{qty_ps}, fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    Table<IntConfig>{qty_ps}, fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    Table<BoolConfig>{qty_ps}, fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    Table<StringConfig>{qty_ps}, fhicl4::exception, is_type_mismatch());
}
