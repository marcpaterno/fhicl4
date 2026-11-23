#ifndef fhiclcpp4_types_detail_ValidateThenSet_h
#define fhiclcpp4_types_detail_ValidateThenSet_h

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/types/detail/ParameterBase.h"
#include "fhiclcpp4/types/detail/ParameterWalker.h"

#include <set>
#include <string>
#include <vector>

namespace fhicl4::detail {

  class ValidateThenSet : public ParameterWalker {
  public:
    ValidateThenSet(ParameterSet const& pset,
                    std::set<std::string> const& keysToIgnore);
    ~ValidateThenSet();

    void check_keys();

  private:
    bool before_action(ParameterBase& p) override;
    void after_action(ParameterBase& p) override;
    void enter_sequence(SequenceBase& p) override;
    void delegated_parameter(DelegateBase&) override;

    void enter_table(TableBase&) override;
    void atom(AtomBase&) override;

    ParameterSet const& pset_;
    std::set<std::string> ignorableKeys_;
    std::vector<std::string> userKeys_;
    std::vector<ParameterBase*> missingParameters_;
  };
}

#endif /* fhiclcpp4_types_detail_ValidateThenSet_h */

// Local variables:
// mode: c++
// End:
