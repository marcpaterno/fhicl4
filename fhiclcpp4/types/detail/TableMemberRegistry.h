#ifndef fhiclcpp4_types_detail_TableMemberRegistry_h
#define fhiclcpp4_types_detail_TableMemberRegistry_h

namespace fhicl4::detail {
  class ParameterBase;

  // Register before initializing the concrete parameter's value so table
  // members are collected in declaration order.
  class RegisterIfTableMember {
  public:
    explicit RegisterIfTableMember(ParameterBase* pb);
  };
}

#endif
