// ======================================================================
//
// test return values from FHiCL files
//
//    The purpose of this test is to verify that all non-table values
//    are accurately retrieved after being validated.
//
// ======================================================================

#include "FixtureBase.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Tuple.h"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include <limits>
#include <string>
#include <vector>

using namespace fhicl4;
using namespace fhicl4::detail;
using namespace std;

namespace {

  constexpr auto tolerance = std::numeric_limits<double>::epsilon();
  constexpr auto ftolerance = std::numeric_limits<float>::epsilon();

  struct Configuration {
    Atom<int> atom{Name("atom")};
    Sequence<int> vec{Name("vec")};
    Sequence<int, 2> arr{Name("arr")};

    Tuple<int, double, bool> tuple{Name("tuple")};
    Tuple<Sequence<int>, double, bool> tupWithVec{Name("tupWithVec")};
    Tuple<Sequence<int, 2>, double, bool> tupWithArr{Name("tupWithArr")};
    Tuple<Tuple<int, float>, double, bool> tupWithTup{Name("tupWithTup")};

    Sequence<Tuple<int, string>> vecWithTup{Name("vecWithTup")};
    Sequence<Tuple<string, int, string>, 2> arrWithTup{Name("arrWithTup")};

    Sequence<Sequence<int>> vecOfVec{Name("vecOfVec")};
    Sequence<Sequence<int, 2>> vecOfArr{Name("vecOfArr")};
    Sequence<Sequence<int>, 2> arrOfVec{Name("arrOfVec")};
    Sequence<Sequence<int, 2>, 2> arrOfArr{Name("arrOfArr")};
  };

  struct Fixture : fhiclcpp4_types::FixtureBase<Configuration> {
    Fixture() : FixtureBase("return_values_from_fcl_t.fcl") {}
  };
}

// provide use of 'Table<Configuration> config'

// [1] Atom<T>
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/atom")
{
  CHECK(config().atom() == 5);
}

// [2] Sequence<T>
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/seq_vector")
{
  auto ref = {3, 5, 8};
  auto val = config().vec();
  CHECK_THAT(val, Catch::Matchers::RangeEquals(ref));
}

// [3] Sequence<T,SZ>
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/seq_array")
{
  auto ref = {4, 9};
  auto val = config().arr();
  CHECK_THAT(val, Catch::Matchers::RangeEquals(ref));
}

// [4] Tuple<T...>
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/tuple")
{
  CHECK(config().tuple.get<0>() == 5);
  CHECK(config().tuple.get<1>() == Catch::Approx(4.3).epsilon(tolerance));
  CHECK(config().tuple.get<2>() == true);
}

// [5] Tuple< Sequence<T>, U...>
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/tuple_with_vector")
{
  auto ref = {4, 1, 4, 67, 89};
  auto val = config().tupWithVec.get<0>();
  CHECK_THAT(val, Catch::Matchers::RangeEquals(ref));
  CHECK(config().tupWithVec.get<1>() == Catch::Approx(4.56789).epsilon(tolerance));
  CHECK(config().tupWithVec.get<2>() == false);
}

// [6] Tuple< Sequence<T,SZ>, U...>
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/tuple_with_array")
{
  auto ref = {5, 16};
  auto val = config().tupWithArr.get<0>();
  CHECK_THAT(val, Catch::Matchers::RangeEquals(ref));
  CHECK(config().tupWithArr.get<1>() == Catch::Approx(46.9).epsilon(tolerance));
  CHECK(config().tupWithArr.get<2>() == true);
}

// [7] Tuple< Tuple<T...>, U...>
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/tuple_with_tuple")
{
  auto tuple0 = config().tupWithTup.get<0>();
  CHECK(std::get<0>(tuple0) == 4);
  CHECK(std::get<1>(tuple0) == Catch::Approx(175.218f).epsilon(ftolerance));
  CHECK(config().tupWithTup.get<1>() == Catch::Approx(87.03).epsilon(tolerance));
  CHECK(config().tupWithTup.get<2>() == false);
}

// [8] Sequence< Tuple<T...> >
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/vec_of_tups")
{
  vector<int> const nums{11, 22};
  vector<string> const strs{"Decay in orbit", "Radiative pion capture"};

  size_t i{};
  for (auto const& elem : config().vecWithTup()) {
    CHECK(std::get<0>(elem) == nums.at(i));
    CHECK(std::get<1>(elem) == strs.at(i++));
  }
}

// [9] Sequence< Tuple<T...>, SZ >
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/arr_of_tups")
{

  vector<string> const prefixes = {"Tchaikovsky wrote ", "Mahler wrote "};
  vector<int> const nums{6, 9};
  string const str = " symphonies";

  size_t i{};
  for (auto const& elem : config().arrWithTup()) {
    CHECK(std::get<0>(elem) == prefixes.at(i));
    CHECK(std::get<1>(elem) == nums.at(i++));
    CHECK(std::get<2>(elem) == str);
  }
}

// [10] Sequence< Sequence<T> >
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/vec_of_vecs")
{
  using vec_t = vector<int>;
  auto ref_vec = {vec_t{1, 4, 6, 8}, vec_t{1, 3}, vec_t{6}};
  auto it = ref_vec.begin();

  for (auto const& val : config().vecOfVec()) {
    auto ref = *it++;
    CHECK_THAT(val, Catch::Matchers::RangeEquals(ref));
  }

  size_t i{};
  for (auto const& ref : ref_vec) {
    auto val = config().vecOfVec(i++);
    CHECK_THAT(val, Catch::Matchers::RangeEquals(ref));
  }
}

// [11] Sequence< Sequence<T,SZ> >
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/vec_of_arrs")
{
  using array_t = array<int, 2>;
  auto ref_vec = {array_t{{1, 6}}, array_t{{2, 12}}, array_t{{3, 18}}};
  auto it = ref_vec.begin();

  for (auto const& val : config().vecOfArr()) {
    auto ref = *it++;
    CHECK_THAT(val, Catch::Matchers::RangeEquals(ref));
  }
}

// [12] Sequence< Sequence<T>,SZ >
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/arr_of_vecs")
{
  auto ref_vec = {vector<int>{1, 2, 3, 4, 5, 6, 7}, vector<int>{8, 9, 10}};
  auto it = ref_vec.begin();

  for (auto const& val : config().arrOfVec()) {
    auto ref = *it++;
    CHECK_THAT(val, Catch::Matchers::RangeEquals(ref));
  }
}

// [13] Sequence< Sequence<T,SZ>, SZ >
TEST_CASE_METHOD(Fixture, "return_values_from_fcl_t/values_from_fcl/arr_of_arrs")
{
  auto ref_vec = {array<int, 2>{{1, 0}}, array<int, 2>{{0, 1}}};
  auto it = ref_vec.begin();

  for (auto const& val : config().arrOfArr()) {
    auto ref = *it++;
    CHECK_THAT(val, Catch::Matchers::RangeEquals(ref));
  }
}
