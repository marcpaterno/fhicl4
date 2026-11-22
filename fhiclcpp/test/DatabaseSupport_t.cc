
#include <catch2/catch_test_macros.hpp>

#include <iostream>
#include <string>
#include <vector>

#include "fhiclcpp/DatabaseSupport.h"
#include "fhiclcpp/ParameterSet.h"
#include "fhiclcpp/lookup_policy.h"

TEST_CASE("DatabaseSupport_t/database_support_test/no_nesting")
{
  std::vector<std::string> records;
  std::vector<std::string> hashes;

  CHECK_NOTHROW(fhicl::decompose_fhicl("db_0.fcl", records, hashes));
  CHECK(records.size() == hashes.size());
  CHECK(records.size() == 1ul);
}

TEST_CASE("DatabaseSupport_t/database_support_test/two_nested")
{
  std::vector<std::string> records;
  std::vector<std::string> hashes;

  fhicl::lookup_policy fpm;
  auto const p = fhicl::ParameterSet::make("db_1.fcl", fpm);
  std::cout << "\n";
  std::cout << "Compact string:\n";
  std::cout << p.to_compact_string() << std::endl;
  std::cout << "Non compact string:\n";
  std::cout << p.to_string() << std::endl;

  CHECK_NOTHROW(fhicl::decompose_fhicl("db_1.fcl", records, hashes));
  CHECK(records.size() == hashes.size());
  CHECK(records.size() == 3ul);
}

TEST_CASE("DatabaseSupport_t/database_support_test/nested_vector")
{
  std::vector<std::string> records;
  std::vector<std::string> hashes;

  fhicl::lookup_policy fpm;
  auto const p = fhicl::ParameterSet::make("db_2.fcl", fpm);
  auto const v = p.get<std::vector<fhicl::ParameterSet>>("a");
  std::cout << "\n";
  std::cout << p.to_compact_string() << std::endl;
  CHECK(v.size() == 2ul);

  CHECK_NOTHROW(fhicl::decompose_fhicl("db_2.fcl", records, hashes));
  CHECK(records.size() == hashes.size());
  CHECK(records.size() == 3ul);
}
