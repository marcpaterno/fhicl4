// ======================================================================
//
// test tableAs
//
// ======================================================================


#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include "FixtureBase.h"
#include "fhiclcpp4/types/OptionalTableAs.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/TableAs.h"

#include <string>

using namespace fhicl4;
using namespace std;

namespace {

  // ===========================================================================
  struct Person {

    string name_;
    unsigned age_{};

    Person() = default;
    Person(string name, unsigned age) : name_{name}, age_{age} {}

    bool
    operator==(Person const& p) const
    {
      return (name_ == p.name_) && (age_ == p.age_);
    }

    bool
    operator!=(Person const& p) const
    {
      return !operator==(p);
    }
  };

  struct PersonConfig {
    Atom<string> name{Name{"name"}};
    Atom<unsigned> age{Name{"age"}};
  };

  Person
  convert(PersonConfig const& config)
  {
    return Person{config.name(), config.age()};
  }

  ostream&
  operator<<(ostream& os, Person const& p)
  {
    return os << "Name: " << p.name_ << "  Age: " << p.age_;
  }

  // ===========================================================================
  struct ContactInfo {
    string street_address;
    string phone_number;
  };

  bool
  operator==(ContactInfo const& a, ContactInfo const& b)
  {
    return a.street_address == b.street_address &&
           a.phone_number == b.phone_number;
  }

  namespace address {
    struct ContactInfoConfig {
      Atom<string> street_address{Name{"street_address"}};
      Atom<string> phone_number{Name{"phone_number"}};
    };

    ContactInfo
    convert(ContactInfoConfig const& config)
    {
      return {config.street_address(), config.phone_number()};
    }
  }

  ostream&
  operator<<(ostream& os, ContactInfo const& info)
  {
    return os << info.street_address << ", " << info.phone_number;
  }

  // ===========================================================================
  struct Household {
    TableAs<Person, PersonConfig> mother{Name{"mother"}};
    TableAs<Person, PersonConfig> father{Name{"father"}, Person{"John", 30}};
    Sequence<TableAs<Person, PersonConfig>> kids{Name("kids")};
    OptionalTableAs<ContactInfo, address::ContactInfoConfig> contact_info{
      Name("contact_info")};
  };

  struct Fixture : fhiclcpp4_types::FixtureBase<Household> {
    Fixture() : FixtureBase("tableAs_t.fcl") {}
  };
}
// provide use of 'Table<Config> config'


TEST_CASE_METHOD(Fixture, "tableAs_t/tableAs_test/tableAs_simple")
{
  auto const mother = config().mother();
  auto const ref = Person{"Angela", 32};
  CHECK(mother == ref);
}

TEST_CASE_METHOD(Fixture, "tableAs_t/tableAs_test/tableAs_conversion")
{
  detail::ParameterBase const& mother_pb = config().mother;
  CHECK(mother_pb.name() == "mother");
  detail::ParameterBase const& contact_info_pb = config().contact_info;
  CHECK(contact_info_pb.name() == "contact_info");
}

TEST_CASE_METHOD(Fixture, "tableAs_t/tableAs_test/tableAs_default_simple")
{
  auto const father = config().father();
  auto const ref = Person{"John", 30};
  CHECK(father == ref);
}

TEST_CASE_METHOD(Fixture, "tableAs_t/tableAs_test/tableAs_inSequence")
{
  auto const kids = config().kids();
  auto const ref = {Person{"Alice", 1},
                    Person{"Bob", 2},
                    Person{"Charlie", 3},
                    Person{"Danielle", 4},
                    Person{"Edgar", 5}};
  CHECK_THAT(kids, Catch::Matchers::RangeEquals(ref));
}

TEST_CASE_METHOD(Fixture, "tableAs_t/tableAs_test/optionalTableAs")
{
  auto const info = config().contact_info();
  REQUIRE(info.has_value());
  auto const ref = ContactInfo{"123 S. 45th Ave.", "(123) 456-7890"};
  CHECK(*info == ref);
}

TEST_CASE("tableAs_t/tableAs_test/optionalTableAs_absent")
{
  auto const pset = ParameterSet::make(R"(
    mother: { name: "Angela" age: 32 }
    kids: []
  )");
  Table<Household> const cfg{pset};
  CHECK_FALSE(cfg().contact_info.hasValue());
  CHECK_FALSE(cfg().contact_info().has_value());
}
