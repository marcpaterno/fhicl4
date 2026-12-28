#ifndef FHICLCPP4_TYPES_DETAIL_TABLEMEMBERREGISTRY_H
#define FHICLCPP4_TYPES_DETAIL_TABLEMEMBERREGISTRY_H

namespace fhicl4::detail {
  class ParameterBase;

  // Register before initializing the concrete parameter's value so table
  // members are collected in declaration order.
  class RegisterIfTableMember {
  public:
    explicit RegisterIfTableMember(ParameterBase* pb);
  };
}

#endif // FHICLCPP4_TYPES_DETAIL_TABLEMEMBERREGISTRY_H
