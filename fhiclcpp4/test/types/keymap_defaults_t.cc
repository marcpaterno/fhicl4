// ======================================================================
//
// test types keymap with defaults:
//
//   The purpose of this test is to verify that types 1-13 create
//   the correct key maps for ParameterSet validation whenever default
//   arguments are included during construction.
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
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/one_atom_t")
{
  KeyMap km;
  Atom<int> test{Name("atom"), 4};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {"atom"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [2] Sequence<T>
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/one_sequence_t")
{
  KeyMap km;
  Sequence<int> test{Name("sequence"), {1, 2, 4}};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {"sequence", "sequence[0]", "sequence[1]", "sequence[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [3] Sequence<T,SZ>
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/one_sequence_2_t")
{
  KeyMap km;
  Sequence<int, 2> test{Name("sequence"), {5, 7}};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {"sequence", "sequence[0]", "sequence[1]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [4] Tuple<T...>
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/one_tuple_t")
{
  KeyMap km;
  Tuple<int, double, bool> test{Name("tuple"), {4, 1.5, false}};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {"tuple", "tuple[0]", "tuple[1]", "tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [5] Tuple< Sequence<T>, U...>
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/seq_in_tuple_t")
{
  KeyMap km;
  Tuple<Sequence<int>, double, bool> test{Name("tuple"),
                                          {{1, 3, 5}, 4.6, true}};
  km.walk_over(test);

  auto map = km.result(); // key_map(&test);
  auto ref = {"tuple",
              "tuple[0]",
              "tuple[0][0]",
              "tuple[0][1]",
              "tuple[0][2]",
              "tuple[1]",
              "tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [6] Tuple< Sequence<T,SZ>, U...>
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/bounded_seq_in_tuple_t")
{
  KeyMap km;
  Tuple<Sequence<int, 2>, double, bool> test{Name("tuple"),
                                             {{9, 15}, 0.2, false}};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {
    "tuple", "tuple[0]", "tuple[0][0]", "tuple[0][1]", "tuple[1]", "tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [7] Tuple< Tuple<T...>, U...>
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/tuple_in_tuple_t")
{
  KeyMap km;
  Tuple<Tuple<int, float>, double, bool> test{Name("tuple"),
                                              {{4, 3.7f}, 8.1, true}};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {
    "tuple", "tuple[0]", "tuple[0][0]", "tuple[0][1]", "tuple[1]", "tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [8] Sequence< Tuple<T...> >
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/tuple_in_seq_t")
{
  KeyMap km;
  Sequence<Tuple<int, float>> test{Name("seqtuple"),
                                   {{2, 5.4f}, {4, 104.5f}, {8, 15.3f}}};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {"seqtuple",
              "seqtuple[0]",
              "seqtuple[0][0]",
              "seqtuple[0][1]",
              "seqtuple[1]",
              "seqtuple[1][0]",
              "seqtuple[1][1]",
              "seqtuple[2]",
              "seqtuple[2][0]",
              "seqtuple[2][1]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [9] Sequence< Tuple<T...>, SZ >
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/tuple_in_seq_2_t")
{
  KeyMap km;
  Sequence<Tuple<int, float>, 2> test{Name("seqtuple"), {{1, 2.3f}, {9, 3.2f}}};
  km.walk_over(test);

  auto map = km.result();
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
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/seq_in_seq_t")
{
  KeyMap km;
  Sequence<Sequence<int>> test{Name("seqseq"), {{1, 5, 7}, {2}}};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {"seqseq",
              "seqseq[0]",
              "seqseq[0][0]",
              "seqseq[0][1]",
              "seqseq[0][2]",
              "seqseq[1]",
              "seqseq[1][0]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [11] Sequence< Sequence<T,SZ> >
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/seq_2_in_seq_t")
{
  KeyMap km;
  Sequence<Sequence<int, 2>> test{Name("seqseq"), {{1, 2}}};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {"seqseq", "seqseq[0]", "seqseq[0][0]", "seqseq[0][1]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [12] Sequence< Sequence<T>, SZ >
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/seq_in_seq_2_t")
{
  KeyMap km;
  Sequence<Sequence<int>, 2> test{Name("seqseq"), {{4}, {1, 4, 9, 1}}};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {"seqseq",
              "seqseq[0]",
              "seqseq[0][0]",
              "seqseq[1]",
              "seqseq[1][0]",
              "seqseq[1][1]",
              "seqseq[1][2]",
              "seqseq[1][3]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [13] Sequence< Sequence<T,SZ>, SZ >
TEST_CASE("keymap_defaults_t/types_keymap_defaults_test/seq_2_in_seq_2_t")
{
  KeyMap km;
  Sequence<Sequence<int, 2>, 2> test{Name("seqseq"), {{6, 7}, {2, 1}}};
  km.walk_over(test);

  auto map = km.result();
  auto ref = {"seqseq",
              "seqseq[0]",
              "seqseq[0][0]",
              "seqseq[0][1]",
              "seqseq[1]",
              "seqseq[1][0]",
              "seqseq[1][1]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}
