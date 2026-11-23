// ======================================================================
//
// test ParameterSet values
//
// ======================================================================

#include "fhiclcpp4/intermediate_table.h"
#include "fhiclcpp4/parse.h"
#include <catch2/catch_test_macros.hpp>

#include <string>

using namespace fhicl4;
using namespace std;

using sequence_t = fhicl4::extended_value::sequence_t;

/*
 * Test case activates the snippet mode; it must be the fist test case in this
 * test suite
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/enable_snippet_mode")
{
  CHECK(::shims::isSnippetMode(true));
}

/*
 * Test case checks if values stored in prolog can be accessed
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/can_access_prolog_01")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " a: 1\n"
                               " b: \"bb\"\n"
                               "END_PROLOG\n"
                               "c: 3\n";
  auto fhicl_table = ::fhicl4::parse_document(document);

  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 3);

  CHECK(fhicl_table.exists("a"));
  auto const& a = fhicl_table.find("a");
  CHECK(a.in_prolog == true);
  CHECK(std::any_cast<std::string>(a.value) == "1");

  CHECK(fhicl_table.exists("b"));
  auto const& b = fhicl_table.find("b");
  CHECK(b.in_prolog == true);
  CHECK(std::any_cast<std::string>(b.value) == "\"bb\"");

  CHECK(fhicl_table.exists("c"));
  auto const& c = fhicl_table.find("c");
  CHECK(c.in_prolog == false);
  CHECK(std::any_cast<std::string>(c.value) == "3");
}

/*
 * Test case checks if values can be retried in the same order as they appear
 * in the fhicl document.
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/preserved_order_of_values_01")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " z: 1.1\n"
                               " a: aa\n"
                               "END_PROLOG\n";
  auto fhicl_table = ::fhicl4::parse_document(document);

  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 2);

  auto it = fhicl_table.begin();

  CHECK(it->second.in_prolog == true);
  CHECK(it->first == "z");
  CHECK(std::any_cast<std::string>(it->second.value) == "1.1");

  std::advance(it, 1);

  CHECK(it->second.in_prolog == true);
  CHECK(it->first == "a");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"aa\"");
}

/*
 * Test case checks if values can be retried in the same order as they appear
 * in the fhicl document.
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/preserved_order_of_values_02")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "z: 1.1\n"
                               "a: aa\n";
  auto fhicl_table = ::fhicl4::parse_document(document);

  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 2);

  auto it = fhicl_table.begin();

  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "z");
  CHECK(std::any_cast<std::string>(it->second.value) == "1.1");

  std::advance(it, 1);

  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "a");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"aa\"");
}

/*
 * Test case checks if values can be retried in the same order as they appear
 * in the fhicl document.
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/preserved_order_of_values_03")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " z: 1.1\n"
                               " a: aa\n"
                               "END_PROLOG\n"
                               "x:xx\n"
                               "c:cc\n";
  auto fhicl_table = ::fhicl4::parse_document(document);

  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 4);

  auto it = fhicl_table.begin();
  CHECK(it->second.in_prolog == true);
  CHECK(it->first == "z");
  CHECK(std::any_cast<std::string>(it->second.value) == "1.1");

  std::advance(it, 1);
  CHECK(it->second.in_prolog == true);
  CHECK(it->first == "a");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"aa\"");

  std::advance(it, 1);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "x");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"xx\"");

  std::advance(it, 1);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "c");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"cc\"");
}

/*
 * Test case checks if the resolving of @local::-style references can be turned
 * off
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/keep_unresolved_references_01")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "z: 1.1\n"
                               "ss: {rr: zz}\n"
                               "mm: @local::ss\n";
  auto fhicl_table = ::fhicl4::parse_document(document);

  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 3);

  CHECK(fhicl_table.exists("mm"));
  auto const& mm = fhicl_table.find("mm");
  CHECK(mm.in_prolog == false);
  CHECK(std::any_cast<std::string>(mm.value) == "\"@local::ss\"");
}

/*
 * Test case checks if the resolving of @local::-style references can be turned
 * off
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/keep_unresolved_references_02")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " z: 1.1\n"
                               " ss: {rr: zz}\n"
                               "END_PROLOG\n"
                               "mm: @local::ss\n";
  auto fhicl_table = ::fhicl4::parse_document(document);

  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 3);

  CHECK(fhicl_table.exists("mm"));
  auto const& mm = fhicl_table.find("mm");
  CHECK(mm.in_prolog == false);
  CHECK(std::any_cast<std::string>(mm.value) == "\"@local::ss\"");
}

/*
 * Test case checks if the resolving of @table::-style references can be turned
 * off
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/keep_unresolved_references_03")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " tt: { a:1 b: 2 }\n"
                               "END_PROLOG\n"
                               "placeholder_table_001:@table::tt\n";
  auto fhicl_table = ::fhicl4::parse_document(document);

  CHECK(fhicl_table.exists("placeholder_table_001"));

  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 2);

  auto const& tt = fhicl_table.find("placeholder_table_001");
  CHECK(tt.in_prolog == false);
  CHECK(std::any_cast<std::string>(tt.value) == "\"@table::tt\"");
}

/*
 * Test case checks if the resolving of @table::-style references can be turned
 * off
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/keep_unresolved_references_04")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " tt: { a:1 b: 2 }\n"
                               " placeholder_table_001:@table::tt\n"
                               "END_PROLOG\n";
  auto fhicl_table = ::fhicl4::parse_document(document);

  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 2);

  CHECK(fhicl_table.exists("placeholder_table_001"));

  auto const& tt = fhicl_table.find("placeholder_table_001");
  CHECK(tt.in_prolog == true);
  CHECK(std::any_cast<std::string>(tt.value) == "\"@table::tt\"");
}

/*
 * Test case checks if the resolving of @sequence::-style references can be
 * turned off
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/keep_unresolved_references_05")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " z: 1.1\n"
                               " ss: [23,24,25]\n"
                               "END_PROLOG\n"
                               "sss:[@sequence::ss, 34, 35]\n";
  auto fhicl_table = ::fhicl4::parse_document(document);

  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 3);

  auto const& sss = fhicl_table.find("sss");
  CHECK(sss.in_prolog == false);
  sequence_t seq = sss;
  CHECK(std::any_cast<std::string>(seq.at(0).value) ==
             "\"@sequence::ss\"");
}

/*
 * Test case checks if the resolving of @sequence::-style references can be
 * turned off
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/keep_unresolved_references_06")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " z: 1.1\n"
                               " ss: [23,24,25]\n"
                               "sss:[@sequence::ss, 34, 35]\n"
                               "END_PROLOG\n";
  auto fhicl_table = ::fhicl4::parse_document(document);
  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 3);

  auto const& sss = fhicl_table.find("sss");
  CHECK(sss.in_prolog == true);
  sequence_t seq = sss;
  CHECK(std::any_cast<std::string>(seq.at(0).value) ==
             "\"@sequence::ss\"");
}

/*
 * Test case checks if the @erase directive can be turned off
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/keep_unresolved_references_07")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " z: 1.1\n"
                               " ss: {rr: zz}\n"
                               "END_PROLOG\n"
                               "mm:@local::ss\n"
                               "mm:@erase\n";
  auto fhicl_table = ::fhicl4::parse_document(document);
  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 4);

  CHECK(fhicl_table.exists("mm"));

  auto const& mm = fhicl_table.find("mm");
  CHECK(mm.in_prolog == false);
  CHECK(std::any_cast<std::string>(mm.value) == "\"@local::ss\"");

  auto it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 1);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "mm");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"@erase\"");
}

/*
 * Test case checks if the "@nil" values are not affected by the parsing shim
 * code
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/keep_nil_01")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " a: @nil\n"
                               " ss: {rr: zz}\n"
                               "END_PROLOG\n"
                               "mm:@nil\n";
  auto fhicl_table = ::fhicl4::parse_document(document);

  CHECK(fhicl_table.exists("mm"));
  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 3);

  auto const& mm = fhicl_table.find("mm");
  CHECK(mm.in_prolog == false);
  CHECK(mm.is_a(::fhicl4::NIL));

  auto const& a = fhicl_table.find("a");
  CHECK(a.in_prolog == true);
  CHECK(a.is_a(::fhicl4::NIL));
}

/*
 * Test case checks if the dot delimiter processing can be turned off
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/keep_dots_in_keynames_01")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " z: 1.1\n"
                               " ss: {rr: zz\n"
                               " h: { hh: {hhh:hhhh } } }\n"
                               "END_PROLOG\n"
                               "h.hh.hhh:h\n";
  auto fhicl_table = ::fhicl4::parse_document(document);
  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 3);

  CHECK(fhicl_table.exists("h.hh.hhh"));

  auto const& h = fhicl_table.find("h.hh.hhh");
  CHECK(h.in_prolog == false);
  CHECK(std::any_cast<std::string>(h.value) == "\"h\"");
}

/*
 * Test case checks if the dot delimiter processing can be turned off
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/keep_dots_in_keynames_02")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "BEGIN_PROLOG\n"
                               " z: 1.1\n"
                               " c:c1\n"
                               "END_PROLOG\n"
                               "h.hh.hhh:h\n"
                               "c.cc.ccc:@local::c\n";
  auto fhicl_table = ::fhicl4::parse_document(document);
  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 4);

  CHECK(fhicl_table.exists("c"));

  auto const& c = fhicl_table.find("c");
  CHECK(c.in_prolog == true);
  CHECK(std::any_cast<std::string>(c.value) == "\"c1\"");

  auto it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 2);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "h.hh.hhh");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"h\"");

  it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 1);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "c.cc.ccc");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"@local::c\"");
}

/*
 * Test case checks if duplicate key value pairs allowed
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/allow_duplicate_kvp_01")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "c:c1\n"
                               "c:c2\n"
                               "h:h1\n"
                               "c:c3\n";
  auto fhicl_table = ::fhicl4::parse_document(document);
  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 4);

  CHECK(fhicl_table.exists("c"));

  auto const& c = fhicl_table.find("c");
  CHECK(c.in_prolog == false);
  CHECK(std::any_cast<std::string>(c.value) == "\"c1\"");

  auto it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 3);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "c");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"c2\"");

  it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 2);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "h");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"h1\"");

  it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 1);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "c");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"c3\"");
}

/*
 * Test case checks if duplicate key value pairs allowed
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/allow_duplicate_kvp_02")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "c.cc:c1\n"
                               "c.cc:c2\n"
                               "h:h1\n"
                               "c.cc:c3\n";
  auto fhicl_table = ::fhicl4::parse_document(document);
  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 4);

  CHECK(fhicl_table.exists("c.cc"));

  auto const& c = fhicl_table.find("c.cc");
  CHECK(c.in_prolog == false);
  CHECK(std::any_cast<std::string>(c.value) == "\"c1\"");

  auto it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 3);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "c.cc");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"c2\"");

  it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 2);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "h");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"h1\"");

  it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 1);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "c.cc");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"c3\"");
}

/*
 * Test case checks if duplicate key value pairs allowed
 */
TEST_CASE("parse_shimmeddocument_test/shimmeddocument_test/allow_duplicate_kvp_03")
{
  CHECK(::shims::isSnippetMode());

  std::string const document = "c.cc:c1\n"
                               "c.cc:c2\n"
                               "h:h1\n"
                               "c.cc:@local::h\n";
  auto fhicl_table = ::fhicl4::parse_document(document);
  CHECK(std::distance(fhicl_table.begin(), fhicl_table.end()) == 4);

  CHECK(fhicl_table.exists("c.cc"));

  auto const& c = fhicl_table.find("c.cc");
  CHECK(c.in_prolog == false);
  CHECK(std::any_cast<std::string>(c.value) == "\"c1\"");

  auto it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 3);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "c.cc");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"c2\"");

  it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 2);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "h");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"h1\"");

  it = fhicl_table.begin();
  std::advance(it, std::distance(fhicl_table.begin(), fhicl_table.end()) - 1);
  CHECK(it->second.in_prolog == false);
  CHECK(it->first == "c.cc");
  CHECK(std::any_cast<std::string>(it->second.value) == "\"@local::h\"");
}
