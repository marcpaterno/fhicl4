include(CetMake)
include(CetMakeCompletions)
include(InstallHeaders)
include(InstallSource)

cet_make_library(SOURCE fhicl_get_impl.cc
  LIBRARIES PRIVATE
    fhiclcpp4::fhiclcpp4
    Boost::program_options
)

cet_make_exec(NAME fhicl-dump
  LIBRARIES PRIVATE
    fhiclcpp4::fhiclcpp4
    Boost::program_options
)

cet_make_exec(NAME fhicl-expand
  LIBRARIES PRIVATE
    fhiclcpp4::fhiclcpp4
    Boost::program_options
)

cet_make_exec(NAME fhicl-get
  LIBRARIES PRIVATE fhiclcpp4::tools
)

cet_make_exec(NAME fhicl-write-db
  LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4 SQLite::SQLite3)

cet_make_completions(fhicl-dump)
cet_make_completions(fhicl-expand)
cet_make_completions(fhicl-get)

install_headers()
install_source(SUBDIRS detail)
