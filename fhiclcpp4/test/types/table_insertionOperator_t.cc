// ======================================================================
//
// test operator<< for Table
//
// ======================================================================


#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/detail/optional_parameter_message.h"

#include <iostream>
#include <string>

using namespace fhicl4;
using namespace std;

namespace {

  struct Config {
    Atom<bool> flag{Name("flag"), true};
    Atom<string> name{Name("name"), "Billy"};
  };

  struct Logger {
    std::string log;

    template <typename T>
    Logger&
    operator<<(T const& t)
    {
      std::ostringstream oss;
      oss << t;
      log.append(oss.str());
      return *this;
    }
  };

  std::string
  reference()
  {
    return "\n   " + detail::optional_parameter_message() +
           "\n\n"
           "   config: {\n"
           "\n"
           "      flag: true  # default\n"
           "\n"
           "      name: \"Billy\"  # default\n"
           "   }\n";
  }

  std::string
  optional_reference()
  {
    return "\n   " + detail::optional_parameter_message() +
           "\n\n"
           " # config: {\n"
           " #\n"
           " #    flag: true  # default\n"
           " #\n"
           " #    name: \"Billy\"  # default\n"
           " # }\n";
  }
}


TEST_CASE("table_insertionOperator_t/table_insertionOperator_test/simple")
{
  Table<Config> config{Name("config")};
  ostringstream oss;
  oss << config;
  auto const& test = oss.str();
  auto const& ref = reference();
  CHECK(test == ref);
}

TEST_CASE("table_insertionOperator_t/table_insertionOperator_test/logger")
{
  Table<Config> config{Name("config")};
  Logger logger;
  logger << config;
  CHECK(logger.log == reference());

  Logger const logger2 = (Logger() << config);
  CHECK(logger2.log == reference());
}

TEST_CASE("table_insertionOperator_t/table_insertionOperator_test/loggerOptional")
{
  OptionalTable<Config> config{Name("config")};
  Logger logger;
  logger << config;
  CHECK(logger.log == optional_reference());

  Logger const logger2 = (Logger() << config);
  CHECK(logger2.log == optional_reference());
}
