#ifndef fhiclcpp4_types_TupleAs_h
#define fhiclcpp4_types_TupleAs_h

#include "fhiclcpp4/type_traits.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/OptionalTuple.h"
#include "fhiclcpp4/types/Tuple.h"
#include "fhiclcpp4/types/detail/ConvertedParameter.h"
#include "fhiclcpp4/types/detail/ParameterBase.h"
#include "fhiclcpp4/types/detail/type_traits_error_msgs.h"

#include <tuple>
#include <utility>

namespace fhicl4 {

  //==================================================================
  // e.g. TupleAs<T,int,double,bool> ====> T(int,double,bool)
  //
  template <typename T, typename... ARGS>
  class TupleAs;

  template <typename T, typename... ARGS>
  class TupleAs<T(ARGS...)> {
  public:
    using default_type = T;
    using via_type = typename OptionalTuple<ARGS...>::value_type;
    using value_type = T;
    using ftype = typename OptionalTuple<ARGS...>::ftype;

    explicit TupleAs(Name&& name) : impl_{std::move(name)} {}
    explicit TupleAs(Name&& name, Comment&& comment)
      : impl_{std::move(name), std::move(comment)}
    {}
    template <fhicl4::maybe_use_param F>
    explicit TupleAs(Name&& name, Comment&& comment, F maybeUse)
      : impl_{std::move(name), std::move(comment), std::move(maybeUse)}
    {}

    // c'tors supporting default values
    explicit TupleAs(Name&& name, T const& t) : impl_{std::move(name), t} {}
    explicit TupleAs(Name&& name, Comment&& comment, T const& t)
      : impl_{std::move(name), std::move(comment), t}
    {}
    template <fhicl4::maybe_use_param F>
    explicit TupleAs(Name&& name, Comment&& comment, F maybeUse, T const& t)
      : impl_{std::move(name), std::move(comment), std::move(maybeUse), t}
    {}

    T
    operator()() const
    {
      return impl_.value(
        [](auto const& via) { return std::make_from_tuple<T>(via); });
    }

    //=================================================================
    // expert only
    struct fhicl_type_tag {};

    operator detail::ParameterBase&()
    {
      return impl_.parameter_base();
    } // Allows implicit conversion from
      // TupleAs to ParameterBase (necessary
      // for ParameterWalker)
  private:
    detail::ConvertedParameter<T, OptionalTuple<ARGS...>> impl_;
  };
}

#endif /* fhiclcpp4_types_TupleAs_h */

// Local variables:
// mode: c++
// End:
