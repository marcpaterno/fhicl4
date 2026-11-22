
#include "CondConfig.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>
#include "fhiclcpp/ParameterSet.h"
#include "fhiclcpp/types/Table.h"
#include "fhiclcpp/types/detail/validationException.h"

#include <iostream>
#include <string>

namespace {

  using namespace fhicl;

  fhicl::ParameterSet
  create_PSet(std::string const& file)
  {
    fhicl::lookup_policy fpm;
    return ParameterSet::make(file, fpm);
  }
}


TEST_CASE("conditional_t/types_keymap_test/cond_01_t")
{
  std::string const file{"cond_01_t.fcl"};
  Table<CondConfig> table{Name("pset")};
  try {
    table.validate(create_PSet(file).get<fhicl::ParameterSet>("pset"));
  }
  catch (fhicl::detail::validationException const& e) {
    std::cout << e.what() << std::endl;
  }
}

TEST_CASE("conditional_t/types_keymap_test/cond_02_t")
{
  std::string const file{"cond_02_t.fcl"};
  Table<CondConfig> table{Name("pset")};
  table.validate(create_PSet(file).get<fhicl::ParameterSet>("pset"));
  CHECK(table().flag() == false);
  CHECK(table().num2() == 4);
  CHECK(table().shape() == "sphere");
  CHECK(table().sphereParams().radius() == 7);
}

TEST_CASE("conditional_t/types_keymap_test/cond_03_t")
{
  std::string const file{"cond_03_t.fcl"};
  Table<CondConfig> table{Name("pset")};
  table.validate(create_PSet(file).get<fhicl::ParameterSet>("pset"));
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
