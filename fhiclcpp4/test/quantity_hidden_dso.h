#ifndef fhiclcpp4_test_quantity_hidden_dso_h
#define fhiclcpp4_test_quantity_hidden_dso_h

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/test/test_quantity_types.h"
#include "fhiclcpp4/unit_system.h"

#include <string>

#define FHICL4_TEST_EXPORT __attribute__((visibility("default")))

namespace fhicl4_test {

  FHICL4_TEST_EXPORT fhicl4::ParameterSet make_hidden_visibility_pset(
    fhicl4::unit_system const& sys);

  FHICL4_TEST_EXPORT TestLength
  read_hidden_visibility_length(fhicl4::ParameterSet const& ps,
                                std::string const& key);

  FHICL4_TEST_EXPORT double read_hidden_visibility_double(
    fhicl4::ParameterSet const& ps,
    std::string const& key);

  FHICL4_TEST_EXPORT std::string walk_hidden_visibility_quantity_text(
    fhicl4::ParameterSet const& ps,
    std::string const& target_key);

} // namespace fhicl4_test

#endif /* fhiclcpp4_test_quantity_hidden_dso_h */
