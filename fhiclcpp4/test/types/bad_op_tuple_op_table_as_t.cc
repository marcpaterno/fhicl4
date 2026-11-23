#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/OptionalTableAs.h"
#include "fhiclcpp4/types/OptionalTuple.h"

#include <string>

using namespace fhicl4;

struct Person {

  std::string name_;
  unsigned age_{};

  Person() = default;
  Person(std::string name, unsigned age) : name_{name}, age_{age} {}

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
  Atom<std::string> name{Name{"name"}};
  Atom<unsigned> age{Name{"age"}};
};

int
main()
{
  [[maybe_unused]] OptionalTuple<int,
                                 char,
                                 OptionalTableAs<Person, PersonConfig>> ot{
    Name{"OptionalTuple"}};
}
