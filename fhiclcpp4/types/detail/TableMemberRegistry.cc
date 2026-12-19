#include "fhiclcpp4/types/detail/TableMemberRegistry.h"
#include "fhiclcpp4/detail/printing_helpers.h"

#include <utility>

namespace fhicl4::detail {

  TableMemberRegistry&
  TableMemberRegistry::instance_()
  {
    static thread_local TableMemberRegistry registry;
    return registry;
  }

  std::vector<ParameterBase*>
  TableMemberRegistry::release_members()
  {
    auto& tables = instance_().tables_;
    auto result = std::exchange(tables.top(), {});
    tables.pop();
    return result;
  }

  void
  TableMemberRegistry::emplace_table_member(ParameterBase* pb)
  {
    instance_().tables_.top().emplace_back(pb);
  }

  void
  TableMemberRegistry::new_table()
  {
    instance_().tables_.emplace();
  }

  RegisterIfTableMember::RegisterIfTableMember(ParameterBase* pb)
  {
    if (is_table_member(pb->key())) {
      TableMemberRegistry::emplace_table_member(pb);
    }
    if (is_table(pb->parameter_type())) {
      TableMemberRegistry::new_table();
    }
  }
}
