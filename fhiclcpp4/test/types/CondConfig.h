#ifndef FHICLCPP4_TEST_TYPES_CONDCONFIG_H
#define FHICLCPP4_TEST_TYPES_CONDCONFIG_H

#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/TupleAs.h"

#include <array>
#include <ostream>
#include <string>

namespace fhicl4 {

  class Vec {
    std::array<int, 3> hls_;

  public:
    Vec(int i, int j, int k) : hls_{{i, j, k}} {}
    auto const&
    operator()() const
    {
      return hls_;
    }
  };

  std::ostream&
  operator<<(std::ostream& os, Vec const& v)
  {
    return os << "Half-lengths are: (" << v()[0] << ", " << v()[1] << ", "
              << v()[2] << ")";
  }

  struct CondConfig {

    Atom<bool> flag{Name("flag")};

    bool
    flag_is_true() const noexcept
    {
      return flag();
    }

    OptionalAtom<int> num1{Name("num1"),
                           Comment("Used if \"flag: true\"."),
                           fhicl4::use_if(this, &CondConfig::flag_is_true)};

    Atom<int> num2{Name("num2"),
                   Comment("Used if \"flag: false\"."),
                   use_unless(this, &CondConfig::flag_is_true)};

    Atom<std::string> shape{Name("shape"), "box"};

    struct BoxParameters {
      TupleAs<Vec(int, int, int)> halfLengths{Name("halfLengths"),
                                              Vec{1, 2, 3}};
      OptionalAtom<std::string> boxName{Name("boxName")};
      Atom<std::string> material{Name("material")};
    };
    Table<BoxParameters> boxParams{Name("parameters"),
                                   Comment("Used if \"shape: box\"."),
                                   [this]() { return shape() == "box"; }};

    struct SphereParameters {
      Atom<int> radius{Name("radius")};
    };
    Table<SphereParameters> sphereParams{
      Name("parameters"),
      Comment("Used if \"shape: sphere\"."),
      [this]() { return shape() == "sphere"; }};
  };
}

#endif // FHICLCPP4_TEST_TYPES_CONDCONFIG_H

// Local variables:
// mode: c++
// End:
