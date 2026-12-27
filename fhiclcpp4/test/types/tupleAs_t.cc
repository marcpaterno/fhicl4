// ======================================================================
//
// test tupleAs
//
// ======================================================================


#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include "FixtureBase.h"
#include "fhiclcpp4/types/OptionalTupleAs.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/TupleAs.h"

#include <string>
#include <vector>

using namespace fhicl4;
using namespace std;

namespace {

  struct ThreeNumbers {
    int i_, j_, k_;
    ThreeNumbers(int i, int j, int k) : i_{i}, j_{j}, k_{k} {}
  };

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

  ostream&
  operator<<(ostream& os, Person const& p)
  {
    return os << "Name: " << p.name_ << "  Age: " << p.age_;
  }

  struct ToVector {

    ToVector(int j, vector<int> const& v)
    {
      for (auto number : v)
        value_.push_back(j * number);
    }

    vector<int> value_;
  };

  struct Config {
    TupleAs<ThreeNumbers(int, int, int)> tn1{Name("numbers1"),
                                             Comment("Vector for Geant")};
    TupleAs<ThreeNumbers(int, int, int)> tn2{Name("numbers2"),
                                             ThreeNumbers{1, 3, 5}};
    OptionalTupleAs<Person(string, unsigned)> person1{Name("person1")};
    TupleAs<Person(string, unsigned)> person2{Name("person2"),
                                              Person{"Jon", 97}};
    TupleAs<ToVector(int, Sequence<int>)> toVector{Name("toVector")};
    Sequence<TupleAs<Person(string, unsigned)>> people{Name("people")};
    Sequence<TupleAs<Person(string, unsigned)>> kids{
      Name("kids"),
      std::vector<Person>{{"Billy", 10}, {"Susie", 14}}};
  };

  struct Fixture : fhiclcpp4_types::FixtureBase<Config> {
    Fixture() : FixtureBase("tupleAs_t.fcl") {}
  };
}
// provide use of 'Table<Config> config'


TEST_CASE_METHOD(Fixture, "tupleAs_t/tupleAs_test/tupleAs_simple")
{
  ThreeNumbers const& tn1 = config().tn1();
  CHECK(tn1.i_ == 1);
  CHECK(tn1.j_ == 9);
  CHECK(tn1.k_ == 17);
}

TEST_CASE_METHOD(Fixture, "tupleAs_t/tupleAs_test/tupleAs_default_value")
{
  ThreeNumbers const& tn2 = config().tn2();
  CHECK(tn2.i_ == 1);
  CHECK(tn2.j_ == 3);
  CHECK(tn2.k_ == 5);
}

TEST_CASE_METHOD(Fixture, "tupleAs_t/tupleAs_test/tupleAs_toVector")
{
  ToVector const& v = config().toVector();
  auto const ref = {5, 10, 15, 20};
  CHECK_THAT(v.value_, Catch::Matchers::RangeEquals(ref));
}

TEST_CASE_METHOD(Fixture, "tupleAs_t/tupleAs_test/tupleAs_inSequence")
{
  auto const& people = config().people();
  auto const ref = {Person{"Alice", 1},
                    Person{"Bob", 2},
                    Person{"Charlie", 3},
                    Person{"Danielle", 4},
                    Person{"Edgar", 5}};
  CHECK_THAT(people, Catch::Matchers::RangeEquals(ref));
}

TEST_CASE_METHOD(Fixture, "tupleAs_t/tupleAs_test/tupleAs_inSequence_2")
{
  auto const& people = config().kids();
  auto const ref = {Person{"Billy", 10}, Person{"Susie", 14}};
  CHECK_THAT(people, Catch::Matchers::RangeEquals(ref));
}

TEST_CASE_METHOD(Fixture, "tupleAs_t/tupleAs_test/optionalTupleAs_absent")
{
  CHECK_FALSE(config().person1.hasValue());
  CHECK_FALSE(config().person1().has_value());
}

TEST_CASE("tupleAs_t/tupleAs_test/optionalTupleAs_present")
{
  auto const pset = ParameterSet::make(R"(
    numbers1: [1, 9, 17]
    person1: ["Dana", 42]
    toVector: [5, [1, 2, 3, 4]]
    people: [["Alice", 1]]
  )");
  Table<Config> const config{pset};
  CHECK(config().person1.hasValue());
  auto const person = config().person1();
  REQUIRE(person.has_value());
  CHECK(*person == Person{"Dana", 42});
}
