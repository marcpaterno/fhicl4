#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/intermediate_table.h"
#include "fhiclcpp4/parse.h"
#include <catch2/catch_test_macros.hpp>

#include <string>
#include <utility>

using namespace fhicl4;

namespace {
  void
  check_protection_error(std::string const& doc)
  {
    try {
      (void)fhicl4::parse_document(doc);
      FAIL("Expected a protection violation");
    }
    catch (exception const& e) {
      CHECK(e.categoryCode() == error::parse_error);
      CHECK(e.history() ==
            exception::CategoryList{"Parse error", "Protection violation"});
      CHECK(std::string{e.what()}.find("-:") != std::string::npos);
    }
  }

  void
  check_expansion_error(std::string const& doc)
  {
    try {
      (void)fhicl4::parse_document(doc);
      FAIL("Expected an expansion protection violation");
    }
    catch (exception const& e) {
      CHECK(e.categoryCode() == error::protection_violation);
      CHECK(e.history() == exception::CategoryList{"Protection violation"});
    }
  }
}

TEST_CASE("Inline and qualified assignments retain binding protection")
{
  for (auto const& doc : {"t: { x: 1\n x: 2 }\n", "t: { x: 1 }\nt.x: 2\n"}) {
    CAPTURE(doc);
    auto table = fhicl4::parse_document(doc);
    CHECK(table.get<int>("t.x") == 2);
    CHECK(table.find("t.x").protection == Protection::NONE);
    CHECK(table.find("t.x").src_info == "-:2");
  }
  for (auto const& doc : {"t: { x @protect_ignore: 1\n x: 2 }\n",
                          "t: { x @protect_ignore: 1 }\nt.x: 2\n"}) {
    CAPTURE(doc);
    auto table = fhicl4::parse_document(doc);
    CHECK(table.get<int>("t.x") == 1);
    CHECK(table.find("t.x").protection == Protection::PROTECT_IGNORE);
    CHECK(table.find("t.x").src_info == "-:1");
  }
  for (auto const& doc :
       {"t: { x @protect_error: 1\n x: 2 }\n",
        "t: { x @protect_error: 1 }\nt.x: 2\n",
        "t: { x: 1\n x @protect_ignore: 2 }\n",
        "t: { x: 1 }\nt.x @protect_ignore: 2\n",
        "t: { x @protect_ignore: 1 x @protect_error: 2 }\n",
        "t: { x @protect_ignore: 1 }\nt.x @protect_error: 2\n"}) {
    CAPTURE(doc);
    check_protection_error(doc);
  }
}

TEST_CASE("Explicit nil and absence differ when increasing protection")
{
  auto inline_absent = fhicl4::parse_document("t: { x @protect_error: 2 }\n");
  CHECK(inline_absent.get<int>("t.x") == 2);
  CHECK(inline_absent.find("t.x").protection == Protection::PROTECT_ERROR);
  CHECK(inline_absent.find("t.x").src_info == "-:1");
  auto absent = fhicl4::parse_document("t: {}\nt.x @protect_error: 2\n");
  CHECK(absent.get<int>("t.x") == 2);
  CHECK(absent.find("t.x").protection == Protection::PROTECT_ERROR);
  auto nil = fhicl4::parse_document("t: { x: @nil }\nt.x @protect_error: 2\n");
  CHECK(nil.get<int>("t.x") == 2);
  CHECK(nil.find("t.x").protection == Protection::PROTECT_ERROR);
  CHECK(nil.find("t.x").src_info == "-:2");
  CHECK(absent.find("t.x").src_info == "-:2");
  check_protection_error("t: { x: @nil x @protect_error: 2 }\n");
  check_protection_error(
    "t: { x @protect_ignore: @nil x @protect_error: 2 }\n");
  auto protected_nil = fhicl4::parse_document(
    "t: { x @protect_ignore: @nil }\nt.x @protect_error: 2\n");
  CHECK(protected_nil.find("t.x").is_a(NIL));
  CHECK(protected_nil.find("t.x").protection == Protection::PROTECT_IGNORE);
  CHECK(protected_nil.find("t.x").src_info == "-:1");
}

TEST_CASE("Inline and qualified erase respect binding protection")
{
  for (auto const& doc :
       {"t: { x: 1 x: @erase }\n", "t: { x: 1 }\nt.x: @erase\n"}) {
    CAPTURE(doc);
    CHECK_FALSE(fhicl4::parse_document(doc).exists("t.x"));
  }
  for (auto const& doc : {"t: { x @protect_ignore: 1 x: @erase }\n",
                          "t: { x @protect_ignore: 1 }\nt.x: @erase\n"}) {
    CAPTURE(doc);
    auto table = fhicl4::parse_document(doc);
    CHECK(table.get<int>("t.x") == 1);
    CHECK(table.find("t.x").protection == Protection::PROTECT_IGNORE);
    CHECK(table.find("t.x").src_info == "-:1");
  }
  check_protection_error("t: { x @protect_error: 1 x: @erase }\n");
  check_protection_error("t: { x @protect_error: 1 }\nt.x: @erase\n");
  for (auto const& doc : {"t: { x: @nil x: @erase missing: @erase }\n",
                          "t: { x: @nil }\nt.x: @erase\nt.missing: @erase\n"}) {
    CAPTURE(doc);
    auto const table = fhicl4::parse_document(doc);
    CHECK_FALSE(table.exists("t.x"));
    CHECK_FALSE(table.exists("t.missing"));
  }
}

TEST_CASE("Protected parents and prolog replacement retain their distinctions")
{
  auto protected_parent =
    fhicl4::parse_document("t @protect_ignore: { x: 1 }\nt.x: 2\n");
  CHECK(protected_parent.get<int>("t.x") == 1);
  CHECK(protected_parent.find("t").protection == Protection::PROTECT_IGNORE);
  CHECK(protected_parent.find("t.x").protection == Protection::NONE);
  CHECK(protected_parent.find("t.x").src_info == "-:1");

  auto replaced = fhicl4::parse_document(
    "BEGIN_PROLOG\nt @protect_error: { x: 1 y: 3 }\nEND_PROLOG\nt.x: 2\n");
  CHECK(replaced.get<int>("t.x") == 2);
  CHECK_FALSE(replaced.exists("t.y"));
  CHECK(replaced.find("t.x").protection == Protection::NONE);
  CHECK(replaced.find("t.x").src_info == "-:4");
}

TEST_CASE("Table expansion compares inline and document destination bindings")
{
  auto inline_value =
    fhicl4::parse_document("s: { x: 2 }\nt: { x: 1 @table::s }\n");
  CHECK(inline_value.get<int>("t.x") == 2);
  CHECK(inline_value.find("t.x").protection == Protection::NONE);
  CHECK(inline_value.find("t.x").src_info == "-:2");
  auto document_value =
    fhicl4::parse_document("s: { x: 2 }\nx: 1\n@table::s\n");
  CHECK(document_value.get<int>("x") == 2);
  CHECK(document_value.find("x").protection == Protection::NONE);
  CHECK(document_value.find("x").src_info == "-:3");

  auto inline_ignore = fhicl4::parse_document(
    "s: { x: 2 }\nt: { x @protect_ignore: 1 @table::s }\n");
  auto document_ignore =
    fhicl4::parse_document("s: { x: 2 }\nx @protect_ignore: 1\n@table::s\n");
  CHECK(inline_ignore.get<int>("t.x") == 1);
  CHECK(inline_ignore.find("t.x").protection == Protection::PROTECT_IGNORE);
  CHECK(inline_ignore.find("t.x").src_info == "-:2");
  CHECK(document_ignore.get<int>("x") == 1);
  CHECK(document_ignore.find("x").protection == Protection::PROTECT_IGNORE);
  CHECK(document_ignore.find("x").src_info == "-:2");

  for (auto const& doc :
       {"s: { x: 2 }\nt: { x @protect_error: 1 @table::s }\n",
        "s: { x: 2 }\nx @protect_error: 1\n@table::s\n",
        "s: { x @protect_ignore: 2 }\nt: { x: 1 @table::s }\n",
        "s: { x @protect_ignore: 2 }\nx: 1\n@table::s\n",
        "s: { x @protect_ignore: 2 }\nt: { x: @nil @table::s }\n"}) {
    CAPTURE(doc);
    check_expansion_error(doc);
  }
  auto document_nil =
    fhicl4::parse_document("s: { x @protect_ignore: 2 }\nx: @nil\n@table::s\n");
  CHECK(document_nil.get<int>("x") == 2);
  CHECK(document_nil.find("x").protection == Protection::PROTECT_IGNORE);
  CHECK(document_nil.find("x").src_info == "-:3");
  check_expansion_error(
    "s: { x @protect_error: 2 }\nt: { x @protect_ignore: @nil @table::s }\n");
  auto protected_nil = fhicl4::parse_document(
    "s: { x @protect_error: 2 }\nx @protect_ignore: @nil\n@table::s\n");
  CHECK(protected_nil.find("x").is_a(NIL));
  CHECK(protected_nil.find("x").protection == Protection::PROTECT_IGNORE);
  CHECK(protected_nil.find("x").src_info == "-:2");

  auto inline_absent =
    fhicl4::parse_document("s: { x @protect_error: 2 }\nt: { @table::s }\n");
  auto document_absent =
    fhicl4::parse_document("s: { x @protect_error: 2 }\n@table::s\n");
  CHECK(inline_absent.get<int>("t.x") == 2);
  CHECK(inline_absent.find("t.x").protection == Protection::PROTECT_ERROR);
  CHECK(document_absent.get<int>("x") == 2);
  CHECK(document_absent.find("x").protection == Protection::PROTECT_ERROR);

  auto prolog = fhicl4::parse_document(
    "BEGIN_PROLOG\nx @protect_error: 1\ns: { x @protect_ignore: 2 }\n"
    "END_PROLOG\n@table::s\n");
  CHECK(prolog.get<int>("x") == 2);
  CHECK_FALSE(prolog.find("x").in_prolog);
  CHECK(prolog.find("x").protection == Protection::PROTECT_IGNORE);
  CHECK(prolog.find("x").src_info == "-:5");

  auto inline_prolog = fhicl4::parse_document(
    "BEGIN_PROLOG\ns: { x @protect_ignore: 2 }\nEND_PROLOG\n"
    "t: { @table::s }\n");
  CHECK(inline_prolog.get<int>("t.x") == 2);
  CHECK_FALSE(inline_prolog.find("t.x").in_prolog);
  CHECK(inline_prolog.find("t.x").protection == Protection::PROTECT_IGNORE);
  CHECK(inline_prolog.find("t.x").src_info == "-:4");
  auto collision = fhicl4::parse_document(
    "BEGIN_PROLOG\ns: { x @protect_ignore: 2 }\nEND_PROLOG\n"
    "t: { x @protect_ignore: 1 @table::s }\n");
  CHECK(collision.get<int>("t.x") == 1);
  CHECK(collision.find("t.x").protection == Protection::PROTECT_IGNORE);
  CHECK(collision.find("t.x").src_info == "-:4");
  check_expansion_error(
    "BEGIN_PROLOG\ns: { x @protect_ignore: 2 }\nEND_PROLOG\n"
    "t: { x @protect_error: 1 @table::s }\n");
}

TEST_CASE("Protected containers retain unprotected children")
{
  auto table = fhicl4::parse_document(
    "t @protect_error: { x: 1 }\ns @protect_ignore: [1, 2]\n");
  CHECK(table.find("t").protection == Protection::PROTECT_ERROR);
  CHECK(table.find("t.x").protection == Protection::NONE);
  CHECK(table.find("s").protection == Protection::PROTECT_IGNORE);
  CHECK(table.find("s[0]").protection == Protection::NONE);
  check_protection_error("t @protect_error: { x @protect_ignore: 1 }\n");
  check_protection_error("s @protect_error: [{ x @protect_ignore: 1 }]\n");
  check_protection_error("t @protect_error: { x: 1 }\nt.x: 2\n");
}

TEST_CASE("Body erase leaves a prolog binding while assignment replaces it")
{
  auto table = fhicl4::parse_document(
    "BEGIN_PROLOG\nt @protect_error: { x: 1 }\nEND_PROLOG\nt.x: @erase\n");
  CHECK(table.exists("t.x"));
  CHECK(table.find("t").in_prolog);
  CHECK(table.find("t.x").src_info == "-:2");
  CHECK(table.find("t").protection == Protection::PROTECT_ERROR);
}

TEST_CASE("Local copies reset only the copied root binding protection")
{
  auto table = fhicl4::parse_document(
    "source @protect_ignore: { child @protect_error: 1 }\n"
    "copy: @local::source\n");
  CHECK(table.find("source").protection == Protection::PROTECT_IGNORE);
  CHECK(table.find("copy").protection == Protection::NONE);
  CHECK(table.find("copy.child").protection == Protection::PROTECT_ERROR);
  CHECK(table.find("copy").src_info == "-:2");
  CHECK(table.find("copy.child").src_info == "-:1");
}

TEST_CASE("Qualified erase reports causes for invalid paths")
{
  for (auto const& [doc, root] :
       {std::pair{"t: 1\nt.x: @erase\n", error::cant_find},
        std::pair{"s: [1]\ns[0]: @erase\n", error::unimplemented}}) {
    CAPTURE(doc);
    try {
      (void)fhicl4::parse_document(doc);
      FAIL("Expected erase failure");
    }
    catch (exception const& e) {
      CHECK(e.categoryCode() == error::parse_error);
      CHECK(e.history() ==
            exception::CategoryList{exception::codeToString(error::parse_error),
                                    exception::codeToString(root)});
    }
  }
}

TEST_CASE(
  "Ignored traversal can create nil and indexed erase skips element protection")
{
  auto ignored = fhicl4::parse_document("t @protect_ignore: {}\nt.x: 2\n");
  CHECK(ignored.exists("t.x"));
  CHECK(ignored.find("t.x").is_a(NIL));
  CHECK(ignored.find("t").protection == Protection::PROTECT_IGNORE);

  auto indexed = fhicl4::parse_document(
    "s: []\ns[0] @protect_error: { x: 1 }\ns[0] . x: @erase\n");
  CHECK(indexed.find("s[0]").protection == Protection::PROTECT_ERROR);
  CHECK_FALSE(indexed.exists("s[0].x"));
  check_protection_error("t @protect_error: {}\nt.missing: @erase\n");
}

TEST_CASE("Right-hand evaluation and whole table replacement are ordered")
{
  try {
    (void)fhicl4::parse_document("x @protect_ignore: 1\nx: @local::missing\n");
    FAIL("Expected failed lookup");
  }
  catch (exception const& e) {
    CHECK(e.categoryCode() == error::cant_find);
  }
  auto replaced =
    fhicl4::parse_document("t: { x @protect_error: 1 }\nt: { y: 2 }\n");
  CHECK_FALSE(replaced.exists("t.x"));
  CHECK(replaced.get<int>("t.y") == 2);
  auto copied = fhicl4::parse_document(
    "BEGIN_PROLOG\nt: { x: 1 y: 2 }\nEND_PROLOG\nt.x: @local::t.y\n");
  CHECK(copied.get<int>("t.x") == 2);
  CHECK_FALSE(copied.exists("t.y"));
  CHECK(copied.find("t.x").src_info == "-:4");
  auto inline_copy = fhicl4::parse_document(
    "BEGIN_PROLOG\nt: { x: 1 y: 2 }\nEND_PROLOG\nt: { x: @local::t.y }\n");
  CHECK(inline_copy.get<int>("t.x") == 2);
  CHECK_FALSE(inline_copy.exists("t.y"));
  CHECK(inline_copy.find("t.x").src_info == "-:4");
  auto protected_qualified = fhicl4::parse_document(
    "BEGIN_PROLOG\nt: { x @protect_ignore: 1 }\nEND_PROLOG\n"
    "t.x @protect_error: 2\n");
  auto protected_inline = fhicl4::parse_document(
    "BEGIN_PROLOG\nt: { x @protect_ignore: 1 }\nEND_PROLOG\n"
    "t: { x @protect_error: 2 }\n");
  for (auto const* result : {&protected_qualified, &protected_inline}) {
    CHECK(result->find("t.x").protection == Protection::PROTECT_ERROR);
    CHECK(result->find("t.x").to_string() == "2");
    CHECK(result->find("t.x").src_info == "-:4");
  }
}

TEST_CASE("Protection combinations agree for existing non-nil destinations")
{
  struct Binding {
    char const* modifier;
    Protection protection;
  };
  constexpr Binding bindings[]{{"", Protection::NONE},
                               {" @protect_ignore", Protection::PROTECT_IGNORE},
                               {" @protect_error", Protection::PROTECT_ERROR}};
  for (auto const& existing : bindings) {
    for (auto const& incoming : bindings) {
      for (bool const inline_destination : {false, true}) {
        auto const first = std::string{"x"} + existing.modifier + ": 1";
        auto const next = std::string{"x"} + incoming.modifier + ": 2";
        auto const doc = inline_destination ?
                           "t: { " + first + "\n" + next + " }" :
                           "t: { " + first + " }\nt." + next;
        CAPTURE(doc);
        if (incoming.protection > existing.protection ||
            existing.protection == Protection::PROTECT_ERROR) {
          check_protection_error(doc);
        } else {
          auto table = fhicl4::parse_document(doc);
          auto const ignored =
            existing.protection == Protection::PROTECT_IGNORE;
          CHECK(table.get<int>("t.x") == (ignored ? 1 : 2));
          CHECK(table.find("t.x").protection == existing.protection);
          CHECK(table.find("t.x").src_info == (ignored ? "-:1" : "-:2"));
        }
      }
    }
  }
}

TEST_CASE(
  "Table expansion protection combinations agree for non-nil destinations")
{
  struct Binding {
    char const* modifier;
    Protection protection;
  };
  constexpr Binding bindings[]{{"", Protection::NONE},
                               {" @protect_ignore", Protection::PROTECT_IGNORE},
                               {" @protect_error", Protection::PROTECT_ERROR}};
  for (auto const& existing : bindings) {
    for (auto const& incoming : bindings) {
      for (bool const inline_destination : {false, true}) {
        auto const source =
          std::string{"s: { x"} + incoming.modifier + ": 2 }\n";
        auto const old = std::string{"x"} + existing.modifier + ": 1";
        auto const doc =
          source + (inline_destination ? "t: { " + old + "\n@table::s }" :
                                         old + "\n@table::s");
        CAPTURE(doc);
        if (incoming.protection > existing.protection ||
            existing.protection == Protection::PROTECT_ERROR) {
          check_expansion_error(doc);
        } else {
          auto table = fhicl4::parse_document(doc);
          auto const key = inline_destination ? "t.x" : "x";
          auto const ignored =
            existing.protection == Protection::PROTECT_IGNORE;
          CHECK(table.get<int>(key) == (ignored ? 1 : 2));
          CHECK(table.find(key).protection == existing.protection);
          CHECK(table.find(key).src_info == (ignored ? "-:2" : "-:3"));
        }
      }
    }
  }
}
