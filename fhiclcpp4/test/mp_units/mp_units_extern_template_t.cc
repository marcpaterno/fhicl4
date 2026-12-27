#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/test/mp_units/test_mp_units_catalog.h"
#include "fhiclcpp4/types/Table.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace fhicl4;
using namespace fhicl4_mp_test;

namespace {

  struct ExternTemplateConfig {
    Atom<Length> pitch{Name{"pitch"}};
    OptionalAtom<Energy> threshold{Name{"threshold"}};
    Sequence<Time> windows{Name{"windows"}};
  };

} // namespace

TEST_CASE("Optional extern template instantiations link and execute cleanly "
          "against a single-TU catalog")
{
  auto const ps = ParameterSet::make(R"(
    pitch: 4.5 cm
    threshold: 750 keV
    windows: [5 ns, 0.02 us]
  )",
                                     mev_catalog());

  CHECK(ps.get<Length>("pitch").numerical_value_in(mm) == Catch::Approx(45.0));
  auto const maybe_pitch = ps.get_if_present<Length>("pitch");
  REQUIRE(maybe_pitch.has_value());
  CHECK(*maybe_pitch == Length{45.0 * mm});

  Table<ExternTemplateConfig> const table{ps};
  CHECK(table().pitch().numerical_value_in(mm) == Catch::Approx(45.0));
  REQUIRE(table().threshold().has_value());
  CHECK(table().threshold()->numerical_value_in(MeV) == Catch::Approx(0.75));
  REQUIRE(table().windows().size() == 2);
  CHECK(table().windows()[0].numerical_value_in(ns) == Catch::Approx(5.0));
  CHECK(table().windows()[1].numerical_value_in(ns) == Catch::Approx(20.0));
}
