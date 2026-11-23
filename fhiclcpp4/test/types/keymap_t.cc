// ======================================================================
//
// test types keymap: verify that types 1-13 create the correct key
//                    maps for ParameterSet validation.
//
// ======================================================================


#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include "KeyMap.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Tuple.h"

#include <string>

using namespace fhicl4;
using namespace fhicl4::detail;
using namespace std;


// [1] Atom<T>
TEST_CASE("keymap_t/types_keymap_test/one_atom_t")
{
  auto map = KeyMap::get<Atom<int>>("atom");
  auto ref = {"atom"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [2] Sequence<T>
TEST_CASE("keymap_t/types_keymap_test/one_sequence_t")
{
  auto map = KeyMap::get<Sequence<int>>("sequence");
  auto ref = {"sequence", "sequence[0]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [3] Sequence<T,SZ>
TEST_CASE("keymap_t/types_keymap_test/one_sequence_2_t")
{
  auto map = KeyMap::get<Sequence<int, 2>>("sequence");
  auto ref = {"sequence", "sequence[0]", "sequence[1]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [4] Tuple<T...>
TEST_CASE("keymap_t/types_keymap_test/one_tuple_t")
{
  auto map = KeyMap::get<Tuple<int, double, bool>>("tuple");
  auto ref = {"tuple", "tuple[0]", "tuple[1]", "tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [5] Tuple< Sequence<T>, U...>
TEST_CASE("keymap_t/types_keymap_test/seq_in_tuple_t")
{
  auto map = KeyMap::get<Tuple<Sequence<int>, double, bool>>("tuple");
  auto ref = {"tuple", "tuple[0]", "tuple[0][0]", "tuple[1]", "tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [6] Tuple< Sequence<T,SZ>, U...>
TEST_CASE("keymap_t/types_keymap_test/bounded_seq_in_tuple_t")
{
  auto map = KeyMap::get<Tuple<Sequence<int, 2>, double, bool>>("tuple");
  auto ref = {
    "tuple", "tuple[0]", "tuple[0][0]", "tuple[0][1]", "tuple[1]", "tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [7] Tuple< Tuple<T...>, U...>
TEST_CASE("keymap_t/types_keymap_test/tuple_in_tuple_t")
{
  auto map = KeyMap::get<Tuple<Tuple<int, float>, double, bool>>("tuple");
  auto ref = {
    "tuple", "tuple[0]", "tuple[0][0]", "tuple[0][1]", "tuple[1]", "tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [8] Sequence< Tuple<T...> >
TEST_CASE("keymap_t/types_keymap_test/tuple_in_seq_t")
{
  auto map = KeyMap::get<Sequence<Tuple<int, float>>>("seqtuple");
  auto ref = {"seqtuple", "seqtuple[0]", "seqtuple[0][0]", "seqtuple[0][1]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [9] Sequence< Tuple<T...>, SZ >
TEST_CASE("keymap_t/types_keymap_test/tuple_in_seq_2_t")
{
  auto map = KeyMap::get<Sequence<Tuple<int, float>, 2>>("seqtuple");
  auto ref = {"seqtuple",
              "seqtuple[0]",
              "seqtuple[0][0]",
              "seqtuple[0][1]",
              "seqtuple[1]",
              "seqtuple[1][0]",
              "seqtuple[1][1]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [10] Sequence< Sequence<T> >
TEST_CASE("keymap_t/types_keymap_test/seq_in_seq_t")
{
  auto map = KeyMap::get<Sequence<Sequence<int>>>("seqseq");
  auto ref = {"seqseq", "seqseq[0]", "seqseq[0][0]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [11] Sequence< Sequence<T,SZ> >
TEST_CASE("keymap_t/types_keymap_test/seq_2_in_seq_t")
{
  auto map = KeyMap::get<Sequence<Sequence<int, 2>>>("seqseq");
  auto ref = {"seqseq", "seqseq[0]", "seqseq[0][0]", "seqseq[0][1]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [12] Sequence< Sequence<T,SZ> >
TEST_CASE("keymap_t/types_keymap_test/seq_in_seq_2_t")
{
  auto map = KeyMap::get<Sequence<Sequence<int>, 2>>("seqseq");
  auto ref = {
    "seqseq", "seqseq[0]", "seqseq[0][0]", "seqseq[1]", "seqseq[1][0]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [13] Sequence< Sequence<T,SZ>, SZ >
TEST_CASE("keymap_t/types_keymap_test/seq_2_in_seq_2_t")
{
  auto map = KeyMap::get<Sequence<Sequence<int, 2>, 2>>("seqseq");
  auto ref = {"seqseq",
              "seqseq[0]",
              "seqseq[0][0]",
              "seqseq[0][1]",
              "seqseq[1]",
              "seqseq[1][0]",
              "seqseq[1][1]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}
