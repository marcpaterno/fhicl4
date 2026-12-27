// ======================================================================
//
// test return values from FHiCL files
//
//    The purpose of this test is to verify that all non-table
//    optional values are accurately retrieved after being validated.
//
// ======================================================================


#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>
#include <catch2/catch_approx.hpp>

#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/OptionalSequence.h"
#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/OptionalTuple.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/Tuple.h"

#include "FixtureBase.h"

#include <limits>
#include <string>

using namespace fhicl4;
using namespace fhicl4::detail;
using namespace std;

namespace {

  constexpr auto tolerance = std::numeric_limits<double>::epsilon();

  struct Physics {
    Tuple<std::string, double> energyCutoff{Name("energyCutoff")};
    OptionalAtom<std::string> moniker{Name("moniker")};
  };

  struct Composer {
    Atom<std::string> composer{Name("composer")};
    OptionalTuple<int, std::string> aSymphonyMoniker{Name("aSymphonyMoniker")};
  };

  struct Configuration {
    OptionalAtom<int> atom{Name("atom")};
    OptionalAtom<std::string> name{Name("name")};
    OptionalTable<Physics> physics{Name("physics")};
    OptionalSequence<int> list1{Name("list1")};
    OptionalSequence<int, 4> list2{Name("list2")};
    OptionalSequence<Sequence<int, 2>> list3{Name("list3")};
    OptionalSequence<Table<Composer>, 4> list4{Name("list4")};
  };

  struct Fixture : fhiclcpp4_types::FixtureBase<Configuration> {
    Fixture() : FixtureBase("return_optionalValues_from_fcl_t.fcl") {}
  };
}

// provide use of 'Table<Configuration> config'

// [1] OptionalAtom<T>
TEST_CASE_METHOD(Fixture, "return_optionalValues_from_fcl_t/optionalValues_from_fcl/optAtom_t")
{
  auto const i = config().atom();
  REQUIRE(i.has_value());
  CHECK(*i == 5);
  CHECK_FALSE(config().name().has_value());
}

// [2] OptionalTable<T>
TEST_CASE_METHOD(Fixture, "return_optionalValues_from_fcl_t/optionalValues_from_fcl/optTable_t")
{
  auto phys = config().physics();
  REQUIRE(phys.has_value());
  auto name = phys->moniker();
  REQUIRE(name.has_value());
  CHECK(*name == "Johnny");
  CHECK(phys->energyCutoff.get<0>() == "QGSP");
  CHECK(phys->energyCutoff.get<1>() == Catch::Approx(14.6).epsilon(tolerance));
}

// [3] OptionalSequence<T>
TEST_CASE_METHOD(Fixture, "return_optionalValues_from_fcl_t/optionalValues_from_fcl/optSeqVector_t1")
{
  CHECK(!config().list1.hasValue());
  CHECK_FALSE(config().list1().has_value());
}

// [4] OptionalSequence<T,SIZE>
TEST_CASE_METHOD(Fixture, "return_optionalValues_from_fcl_t/optionalValues_from_fcl/optSeqVector_t2")
{
  auto const ref = {1, 2, 4, 8};
  CHECK(config().list2.hasValue());
  auto const intList = config().list2();
  REQUIRE(intList.has_value());
  CHECK_THAT(*intList, Catch::Matchers::RangeEquals(ref));
}

// [5] OptionalSequence<T>
TEST_CASE_METHOD(Fixture, "return_optionalValues_from_fcl_t/optionalValues_from_fcl/optSeqVector_t3")
{
  auto intLists = config().list3();
  CHECK(intLists.has_value());

  decltype(intLists)::value_type const ref{
    {{0, 1}}, {{1, 2}}, {{2, 4}}, {{3, 8}}};
  std::size_t i{};
  for (auto const& list : *intLists) {
    CHECK_THAT(list, Catch::Matchers::RangeEquals(ref[i]));
    ++i;
  }
}

// [6] OptionalSequence<T>
TEST_CASE_METHOD(Fixture, "return_optionalValues_from_fcl_t/optionalValues_from_fcl/optSeqVector_t4")
{
  auto const composers = config().list4();
  REQUIRE(composers.has_value());

  std::array<std::string, 4> const ref{
    {"Mozart", "Beethoven", "Brahms", "Mahler"}};

  std::size_t i{};
  for (auto const& comp : *composers) {
    CHECK(comp.composer() == ref[i]);
    ++i;
  }
}

// [7] OptionalTuple<T>
TEST_CASE_METHOD(Fixture, "return_optionalValues_from_fcl_t/optionalValues_from_fcl/optTuple_t")
{
  enum composer_t { Mozart, Beethoven, Brahms, Mahler };

  auto const composers = config().list4();
  REQUIRE(composers.has_value());

  std::array<int, 4> const symphonyNumbers{{41, 3, 0, 8}};
  std::array<std::string, 4> const symphonyMonikers{
    {"Jupiter", "Eroica", "", "Symphony for a Thousand"}};
  std::size_t i{};
  for (auto const& comp : *composers) {
    auto const moniker = comp.aSymphonyMoniker();
    if (i != static_cast<composer_t>(Brahms)) {
      REQUIRE(moniker.has_value());
      CHECK(std::get<int>(*moniker) == symphonyNumbers[i]);
      CHECK(std::get<std::string>(*moniker) == symphonyMonikers[i]);
    } else {
      CHECK_FALSE(moniker.has_value());
    }
    ++i;
  }
}

TEST_CASE("return_optionalValues_from_fcl_t/optionalValues_from_fcl/"
          "optTable_absent_and_optSeqVector_present")
{
  auto const pset = ParameterSet::make("list1: [3, 5, 8]");
  Table<Configuration> const cfg{pset};
  CHECK_FALSE(cfg().physics.hasValue());
  CHECK_FALSE(cfg().physics().has_value());

  auto const ref = {3, 5, 8};
  CHECK(cfg().list1.hasValue());
  auto const first = cfg().list1();
  auto const second = cfg().list1();
  REQUIRE(first.has_value());
  REQUIRE(second.has_value());
  CHECK_THAT(*first, Catch::Matchers::RangeEquals(ref));
  CHECK_THAT(*second, Catch::Matchers::RangeEquals(ref));
}
