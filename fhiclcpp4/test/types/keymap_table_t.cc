// ======================================================================
//
// test types keymap for tables:
//
//   The purpose of this test is to verify that types 14-21 below create
//   the correct key maps for ParameterSet validation.
//
// ======================================================================


#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include "KeyMap.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/TableFragment.h"
#include "fhiclcpp4/types/Tuple.h"

#include <string>

using namespace fhicl4;
using namespace fhicl4::detail;
using namespace std;

namespace {
  struct S {
    Atom<int> test{Name("atom")};
    Sequence<int, 2> seq{Name("sequence")};
    Tuple<int, double, bool> tuple{Name("tuple")};
  };
}


// [14] Table<S>
TEST_CASE("keymap_table_t/types_keymap_test/table_t")
{
  auto map = KeyMap::get<Table<S>>("table");
  auto ref = {"table",
              "table.atom",
              "table.sequence",
              "table.sequence[0]",
              "table.sequence[1]",
              "table.tuple",
              "table.tuple[0]",
              "table.tuple[1]",
              "table.tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [15] Sequence< Table<S> >
TEST_CASE("keymap_table_t/types_keymap_test/table_in_seq_t")
{
  auto map = KeyMap::get<Sequence<Table<S>>>("seqtable");

  auto ref = {"seqtable",
              "seqtable[0]",
              "seqtable[0].atom",
              "seqtable[0].sequence",
              "seqtable[0].sequence[0]",
              "seqtable[0].sequence[1]",
              "seqtable[0].tuple",
              "seqtable[0].tuple[0]",
              "seqtable[0].tuple[1]",
              "seqtable[0].tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [16] Sequence< Table<S>,2 >
TEST_CASE("keymap_table_t/types_keymap_test/table_in_seq_2_t")
{
  auto map = KeyMap::get<Sequence<Table<S>, 2>>("seqtable");
  auto ref = {"seqtable",
              "seqtable[0]",
              "seqtable[0].atom",
              "seqtable[0].sequence",
              "seqtable[0].sequence[0]",
              "seqtable[0].sequence[1]",
              "seqtable[0].tuple",
              "seqtable[0].tuple[0]",
              "seqtable[0].tuple[1]",
              "seqtable[0].tuple[2]",
              "seqtable[1]",
              "seqtable[1].atom",
              "seqtable[1].sequence",
              "seqtable[1].sequence[0]",
              "seqtable[1].sequence[1]",
              "seqtable[1].tuple",
              "seqtable[1].tuple[0]",
              "seqtable[1].tuple[1]",
              "seqtable[1].tuple[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [17] Tuple< Table<S>, U... >
TEST_CASE("keymap_table_t/types_keymap_test/table_in_tuple_t")
{
  auto map = KeyMap::get<Tuple<Table<S>, int, double>>("tuptable");
  auto ref = {"tuptable",
              "tuptable[0]",
              "tuptable[0].atom",
              "tuptable[0].sequence",
              "tuptable[0].sequence[0]",
              "tuptable[0].sequence[1]",
              "tuptable[0].tuple",
              "tuptable[0].tuple[0]",
              "tuptable[0].tuple[1]",
              "tuptable[0].tuple[2]",
              "tuptable[1]",
              "tuptable[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [18] Tuple< Sequence< Table<S> >, U... >
TEST_CASE("keymap_table_t/types_keymap_test/seqtable_in_tuple_t")
{
  auto map = KeyMap::get<Tuple<Sequence<Table<S>>, int, double>>("seqtuptable");
  auto ref = {"seqtuptable",
              "seqtuptable[0]",
              "seqtuptable[0][0]",
              "seqtuptable[0][0].atom",
              "seqtuptable[0][0].sequence",
              "seqtuptable[0][0].sequence[0]",
              "seqtuptable[0][0].sequence[1]",
              "seqtuptable[0][0].tuple",
              "seqtuptable[0][0].tuple[0]",
              "seqtuptable[0][0].tuple[1]",
              "seqtuptable[0][0].tuple[2]",
              "seqtuptable[1]",
              "seqtuptable[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [19] Tuple< Sequence< Table<S>, SZ >, U... >
TEST_CASE("keymap_table_t/types_keymap_test/seqtable_2_in_tuple_t")
{
  auto map =
    KeyMap::get<Tuple<Sequence<Table<S>, 2>, int, double>>("seqtuptable");
  auto ref = {"seqtuptable",
              "seqtuptable[0]",
              "seqtuptable[0][0]",
              "seqtuptable[0][0].atom",
              "seqtuptable[0][0].sequence",
              "seqtuptable[0][0].sequence[0]",
              "seqtuptable[0][0].sequence[1]",
              "seqtuptable[0][0].tuple",
              "seqtuptable[0][0].tuple[0]",
              "seqtuptable[0][0].tuple[1]",
              "seqtuptable[0][0].tuple[2]",
              "seqtuptable[0][1]",
              "seqtuptable[0][1].atom",
              "seqtuptable[0][1].sequence",
              "seqtuptable[0][1].sequence[0]",
              "seqtuptable[0][1].sequence[1]",
              "seqtuptable[0][1].tuple",
              "seqtuptable[0][1].tuple[0]",
              "seqtuptable[0][1].tuple[1]",
              "seqtuptable[0][1].tuple[2]",
              "seqtuptable[1]",
              "seqtuptable[2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [20] Sequence< Tuple< Table<S>, U... > >
TEST_CASE("keymap_table_t/types_keymap_test/tuptable_in_seq_t")
{
  auto map = KeyMap::get<Sequence<Tuple<Table<S>, int, double>>>("tupseqtable");
  auto ref = {"tupseqtable",
              "tupseqtable[0]",
              "tupseqtable[0][0]",
              "tupseqtable[0][0].atom",
              "tupseqtable[0][0].sequence",
              "tupseqtable[0][0].sequence[0]",
              "tupseqtable[0][0].sequence[1]",
              "tupseqtable[0][0].tuple",
              "tupseqtable[0][0].tuple[0]",
              "tupseqtable[0][0].tuple[1]",
              "tupseqtable[0][0].tuple[2]",
              "tupseqtable[0][1]",
              "tupseqtable[0][2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [21] Sequence< Tuple< Table<S>, U... >, SZ >
TEST_CASE("keymap_table_t/types_keymap_test/tuptable_in_seq_2_t")
{
  auto map =
    KeyMap::get<Sequence<Tuple<Table<S>, int, double>, 2>>("tupseqtable");
  auto ref = {"tupseqtable",
              "tupseqtable[0]",
              "tupseqtable[0][0]",
              "tupseqtable[0][0].atom",
              "tupseqtable[0][0].sequence",
              "tupseqtable[0][0].sequence[0]",
              "tupseqtable[0][0].sequence[1]",
              "tupseqtable[0][0].tuple",
              "tupseqtable[0][0].tuple[0]",
              "tupseqtable[0][0].tuple[1]",
              "tupseqtable[0][0].tuple[2]",
              "tupseqtable[0][1]",
              "tupseqtable[0][2]",
              "tupseqtable[1]",
              "tupseqtable[1][0]",
              "tupseqtable[1][0].atom",
              "tupseqtable[1][0].sequence",
              "tupseqtable[1][0].sequence[0]",
              "tupseqtable[1][0].sequence[1]",
              "tupseqtable[1][0].tuple",
              "tupseqtable[1][0].tuple[0]",
              "tupseqtable[1][0].tuple[1]",
              "tupseqtable[1][0].tuple[2]",
              "tupseqtable[1][1]",
              "tupseqtable[1][2]"};
  CHECK_THAT(map, Catch::Matchers::RangeEquals(ref));
}

// [21] Sequence< Tuple< Table<S>, U... >, SZ >
TEST_CASE("keymap_table_t/types_keymap_test/tablefragment_t")
{
  TableFragment<S> tf;
  CHECK(tf().test.key() == "atom");

  {
    KeyMap km;
    km.walk_over(tf().seq);
    auto mapseq = km.result();
    auto refseq = {"sequence", "sequence[0]", "sequence[1]"};
    CHECK_THAT(mapseq, Catch::Matchers::RangeEquals(refseq));
  }

  {
    KeyMap km;
    km.walk_over(tf().tuple);
    auto maptup = km.result();
    auto reftup = {"tuple", "tuple[0]", "tuple[1]", "tuple[2]"};
    CHECK_THAT(maptup, Catch::Matchers::RangeEquals(reftup));
  }
}
