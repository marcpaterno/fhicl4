#ifndef fhiclcpp4_types_detail_ParameterMetadata_h
#define fhiclcpp4_types_detail_ParameterMetadata_h

#include "fhiclcpp4/types/Comment.h"
#include "fhiclcpp4/types/Name.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/types/detail/ParameterArgumentTypes.h"
#include "fhiclcpp4/types/detail/strip_containing_names.h"

#include <string>

namespace fhicl4::detail {

  class ParameterBase;

  class ParameterMetadata {
  public:
    ParameterMetadata() = default;

    ParameterMetadata(Name const& name = Name(),
                      Comment const& comment = Comment(""),
                      par_style const parStyle = par_style::NTYPES,
                      par_type const parType = par_type::NTYPES)
      : key_{ConstructionScope::bind_name(name.value)}
      , name_{name.value}
      , comment_{comment.value}
      , parStyle_{parStyle}
      , parType_{parType}
    {}

    std::string const&
    key() const
    {
      return key_;
    }
    std::string const&
    name() const
    {
      return name_;
    }
    std::string const&
    comment() const
    {
      return comment_;
    }

    bool
    has_default() const
    {
      return parStyle_ == par_style::DEFAULT ||
             parStyle_ == par_style::DEFAULT_CONDITIONAL;
    }

    bool
    is_optional() const
    {
      return parStyle_ == par_style::OPTIONAL ||
             parStyle_ == par_style::OPTIONAL_CONDITIONAL;
    }

    bool
    is_conditional() const
    {
      return parStyle_ == par_style::REQUIRED_CONDITIONAL ||
             parStyle_ == par_style::OPTIONAL_CONDITIONAL ||
             parStyle_ == par_style::DEFAULT_CONDITIONAL;
    }

    par_type
    type() const
    {
      return parType_;
    }

    void
    set_par_style(par_style const vt)
    {
      parStyle_ = vt;
    }

  private:
    std::string key_{};
    std::string name_{};
    std::string comment_{};
    par_style parStyle_{par_style::NTYPES};
    par_type parType_{par_type::NTYPES};
  };
}

#endif /* fhiclcpp4_types_detail_ParameterMetadata_h */

// Local variables:
// mode: c++
// End:
