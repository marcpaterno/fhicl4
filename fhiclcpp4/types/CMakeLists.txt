cet_make_library(LIBRARY_NAME fhiclcpp4_types
  SOURCE
    DelegatedParameter.cc
    Name.cc
    OptionalDelegatedParameter.cc
    detail/MaybeDisplayParent.cc
    detail/NameStackRegistry.cc
    detail/ParameterBase.cc
    detail/ParameterWalkerImpl.cc
    detail/PrintAllowedConfiguration.cc
    detail/SearchAllowedConfiguration.cc
    detail/TableBase.cc
    detail/TableMemberRegistry.cc
    detail/ValidateThenSet.cc
    detail/check_nargs_for_bounded_sequences.cc
    detail/ostream_helpers.cc
    detail/strip_containing_names.cc
  LIBRARIES
    PUBLIC
      fhiclcpp4::fhiclcpp4
    PRIVATE
      TBB::tbb
)

install_headers(SUBDIRS detail)
install_source(SUBDIRS detail)
