
#include "CondConfig.h"
#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/detail/validationException.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include <iostream>
#include <string>

namespace {

  using namespace fhicl4;

  fhicl4::ParameterSet
  create_PSet(std::string const& file)
  {
    fhicl4::lookup_policy fpm;
    return ParameterSet::make(file, fpm);
  }
}


TEST_CASE("conditional_t/types_keymap_test/cond_01_t")
{
  std::string const file{"cond_01_t.fcl"};
  Table<CondConfig> table{Name("pset")};
  try {
    table.validate(create_PSet(file).get<fhicl4::ParameterSet>("pset"));
  }
  catch (fhicl4::detail::validationException const& e) {
    std::cout << e.what() << std::endl;
  }
}

TEST_CASE("conditional_t/types_keymap_test/cond_02_t")
{
  std::string const file{"cond_02_t.fcl"};
  Table<CondConfig> table{Name("pset")};
  table.validate(create_PSet(file).get<fhicl4::ParameterSet>("pset"));
  CHECK(table().flag() == false);
  CHECK(table().num2() == 4);
  CHECK(table().shape() == "sphere");
  CHECK(table().sphereParams().radius() == 7);
}

TEST_CASE("conditional_t/types_keymap_test/cond_03_t")
{
  std::string const file{"cond_03_t.fcl"};
  Table<CondConfig> table{Name("pset")};
  table.validate(create_PSet(file).get<fhicl4::ParameterSet>("pset"));
  CHECK(table().flag() == true);
  int number{16};
  CHECK(table().num1(number) == false);
  CHECK(table().shape() == "box");
  auto ref = {4, 9, 2};
  auto hls = table().boxParams().halfLengths();
  CHECK_THAT(hls(), Catch::Matchers::RangeEquals(ref));
  CHECK(table().boxParams().material() == "Wood");
  std::string name;
  CHECK(table().boxParams().boxName(name) == true);
  CHECK(name == "Stan");
}
