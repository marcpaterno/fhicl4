
#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp/types/Atom.h"
#include "fhiclcpp/types/ConfigurationTable.h"
#include "fhiclcpp/types/Sequence.h"
#include "fhiclcpp/types/Table.h"
#include "fhiclcpp/types/Tuple.h"
#include "fhiclcpp/types/detail/SearchAllowedConfiguration.h"

#include <string>

using namespace fhicl;
using namespace fhicl::detail;
using namespace std;
auto supports_key = SearchAllowedConfiguration::supports_key;

namespace {

  struct S {
    Atom<int> test{Name{"atom"}};
    Sequence<int, 2> seq{Name{"sequence"}};
    Tuple<int, double, bool> tuple{Name{"tuple"}};
    struct U {
      Atom<int> test{Name{"nested_atom"}};
    };
    Tuple<Sequence<int, 2>, bool> tuple2{Name{"tuple2"}};
    Table<U> table2{Name{"table2"}};
  };
}

TEST_CASE(
  "searchAllowedConfiguration_t/searchAllowedConfiguration_test/table_t")
{
  WrappedTable<S> const t{Name{"table"}};
  auto const* schema = t.parameter_base();
  REQUIRE(schema != nullptr);
  CHECK(supports_key(*schema, "atom"));
  CHECK(!supports_key(*schema, "table.atom"));
  CHECK(!supports_key(*schema, "table.sequence"));
  CHECK(supports_key(*schema, "sequence"));
  CHECK(supports_key(*schema, "sequence[0]"));
  CHECK(!supports_key(*schema, "[0]"));
  CHECK(supports_key(*schema, "table2"));
  CHECK(supports_key(*schema, "tuple2[0][1]"));
  CHECK(supports_key(*schema, "tuple2[1]"));
}

TEST_CASE(
  "searchAllowedConfiguration_t/searchAllowedConfiguration_test/seqInSeq_t")
{
  Sequence<Sequence<int, 2>> s{Name{"nestedSequence"}};
  CHECK(supports_key(s, "[0]"));
  CHECK(supports_key(s, "[0][0]"));
  CHECK(supports_key(s, "[0][1]"));
}
