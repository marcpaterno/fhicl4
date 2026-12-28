#include "fhicl4/types/detail/TableMemberRegistry.h"
#include "fhicl4/types/detail/ConstructionScope.h"

namespace fhicl4::detail {

  RegisterIfTableMember::RegisterIfTableMember(ParameterBase* pb)
  {
    ConstructionScope::register_parameter(pb);
  }
}
