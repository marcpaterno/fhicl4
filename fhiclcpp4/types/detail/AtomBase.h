#ifndef fhiclcpp4_types_detail_AtomBase_h
#define fhiclcpp4_types_detail_AtomBase_h

#include "fhiclcpp4/type_traits.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/detail/ParameterBase.h"

namespace fhicl4::detail {
  class AtomBase : public ParameterBase {
  public:
    template <fhicl4::maybe_use_param F>
    AtomBase(Name const& name,
             Comment const& comment,
             par_style const vt,
             F maybeUse)
      : ParameterBase{name, comment, vt, par_type::ATOM, maybeUse}
    {}

    std::string
    stringified_value() const
    {
      return get_stringified_value();
    }

    struct fhicl_atom_tag {};

  private:
    virtual std::string get_stringified_value() const = 0;
  };
}

#endif /* fhiclcpp4_types_detail_AtomBase_h */

// Local variables:
// mode: c++
// End:
