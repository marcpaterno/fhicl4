#include "fhiclcpp4/exception.h"
#include <catch2/catch_test_macros.hpp>

#include <exception>
#include <sstream>
#include <string_view>

TEST_CASE("FHiCL exceptions preserve category codes and labels")
{
  using enum fhicl4::error;
  struct Category {
    fhicl4::error code;
    std::string_view label;
  };
  constexpr Category categories[]{
    {cant_find, "Can't find key"},
    {cant_happen, "Can't happen"},
    {cant_insert, "Can't insert key"},
    {number_is_too_large, "Excessive value"},
    {parse_error, "Parse error"},
    {type_mismatch, "Type mismatch"},
    {protection_violation, "Protection violation"},
    {cant_open_db, "Can't open DB"},
    {sql_error, "SQL error"},
    {unimplemented, "Unimplemented feature"},
    {other, "Other error"},
  };
  for (auto const& [code, label] : categories) {
    CAPTURE(label);
    fhicl4::exception const diagnostic{code};
    CHECK(fhicl4::exception::codeToString(code) == label);
    CHECK(diagnostic.categoryCode() == code);
    CHECK(diagnostic.returnCode() == static_cast<int>(code));
    CHECK(diagnostic.category() == label);
    CHECK(diagnostic.root_cause() == label);
    CHECK(std::string_view{diagnostic.what()}.contains(label));
  }
}

TEST_CASE("FHiCL exceptions retain context and nested causes when thrown")
{
  using fhicl4::exception;
  exception cause{fhicl4::cant_find, "Missing key:"};
  cause << "server.port" << std::endl;
  exception const context{fhicl4::type_mismatch, "Reading server", cause};
  auto load = [&] {
    throw exception{fhicl4::parse_error, "Loading config.fcl", context}
      << "line " << 12;
  };

  CHECK_THROWS_AS(load(), std::exception);
  try {
    load();
    FAIL("Expected a FHiCL exception");
  }
  catch (exception const& diagnostic) {
    CHECK(diagnostic.category() == "Parse error");
    CHECK(diagnostic.root_cause() == "Can't find key");
    CHECK(diagnostic.history() == exception::CategoryList{"Parse error",
                                                          "Type mismatch",
                                                          "Can't find key"});

    std::ostringstream streamed;
    streamed << diagnostic;
    auto const rendered = streamed.str();
    std::exception const& base = diagnostic;
    std::string_view const message{base.what()};
    for (std::string_view const text : {"Loading config.fcl",
                                        "Reading server",
                                        "Missing key",
                                        "server.port",
                                        "line 12"}) {
      CAPTURE(text);
      CHECK(message.contains(text));
      CHECK(rendered.contains(text));
    }
  }
}
