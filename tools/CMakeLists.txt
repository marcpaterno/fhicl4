include(CetMake)
include(CetMakeCompletions)
include(InstallHeaders)
include(InstallSource)

cet_make_library(SOURCE
    detail/unit_loader.cc
    fhicl_dump_main.cc
    fhicl_get_main.cc
  LIBRARIES PRIVATE
    fhiclcpp4::fhiclcpp4
    Boost::program_options
    ${CMAKE_DL_LIBS}
)

cet_make_exec(NAME fhicl-dump
  LIBRARIES PRIVATE fhiclcpp4::tools
)

cet_make_exec(NAME fhicl-expand
  LIBRARIES PRIVATE
    fhiclcpp4::fhiclcpp4
    Boost::program_options
)

cet_make_exec(NAME fhicl-get
  LIBRARIES PRIVATE fhiclcpp4::tools
)

if(DEFINED fhicl4_loader_origin)
  if(IS_ABSOLUTE "${fhicl4_LIBRARY_DIR}")
    set(fhicl4_tool_rpath "${fhicl4_LIBRARY_DIR}")
  elseif(IS_ABSOLUTE "${fhicl4_BIN_DIR}")
    set(fhicl4_tool_rpath "${CMAKE_INSTALL_PREFIX}/${fhicl4_LIBRARY_DIR}")
  else()
    file(RELATIVE_PATH lib_from_bin
      "${CMAKE_INSTALL_PREFIX}/${fhicl4_BIN_DIR}"
      "${CMAKE_INSTALL_PREFIX}/${fhicl4_LIBRARY_DIR}")
    set(fhicl4_tool_rpath "${fhicl4_loader_origin}/${lib_from_bin}")
  endif()
endif()

foreach(tool IN ITEMS fhicl-dump fhicl-expand fhicl-get)
  if(DEFINED fhicl4_tool_rpath)
    set_property(TARGET ${tool} APPEND PROPERTY INSTALL_RPATH "${fhicl4_tool_rpath}")
  endif()
  cet_make_completions(${tool})
endforeach()

install_headers()
install_source(SUBDIRS detail)
