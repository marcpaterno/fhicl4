// ======================================================================
//
// test of to_indented_string with annotations
//
// ======================================================================

#include "fhicl4/ParameterSet.h"
#include "fhicl4/intermediate_table.h" // IWYU pragma: keep
#include "fhicl4/lookup_policy.h"
#include "fhicl4/parse.h"

#include <cstdlib>
#include <iostream>
#include <string>

int
main()
{

  // Configuration file lookup policy.
  char const* fhicl_env = getenv("FHICL_FILE_PATH");
  std::string search_path;
  if (fhicl_env == nullptr) {
    std::cerr << "Expected environment variable FHICL_FILE_PATH is "
              << "missing or empty: using \".\"\n";
    search_path = ".:";
  } else {
    search_path = std::string(fhicl_env) + ":";
  }

  fhicl4::lookup_policy policy{fhicl4::lookup_policy::mode::all, search_path};
  std::string const in{"to_indented_string_annotated_test.fcl"};

  auto const tbl = fhicl4::parse_document(in, policy);
  auto pset = fhicl4::ParameterSet::make(tbl);

  pset.put<int>("another_number", 4);
  pset.put_or_replace<int>("some_number", 8);
  pset.put_or_replace<double>("double", 234.6);

  std::cout << pset.to_indented_string(0, true) << std::endl;
}
