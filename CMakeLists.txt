cmake_minimum_required(VERSION 3.18.2 FATAL_ERROR)

find_package(cetmodules 2.13.00 REQUIRED)
project(fhicl4 VERSION 4.19.02 LANGUAGES CXX)

include(CetCMakeEnv)
include(SetCompilerFlags)
include(CetCMakeConfig)

set(fhicl4_NAMESPACE fhiclcpp4)
cet_cmake_env()

cet_set_compiler_flags(DIAGS VIGILANT DWARF_VER 4
  WERROR
  NO_UNDEFINED
  EXTRA_FLAGS -pedantic
)

cet_report_compiler_flags(REPORT_THRESHOLD VERBOSE)

find_package(Boost COMPONENTS program_options REQUIRED EXPORT)

# source code
add_subdirectory(fhiclcpp4)
add_subdirectory(tools)

# packaging utility
cet_cmake_config(CONFIG_POST_DEPS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/xxhash-dependency.cmake")

include(CMakePackageConfigHelpers)
function(configure_fhiclcpp4_install_package)
  # Match the root resolved by cetmodules, which may generate its config
  # in a deferred call. Older cetmodules use the project library directory.
  if(DEFINED fhicl4_CONFIG_OUTPUT_ROOT_DIR)
    set(config_root "${fhicl4_CONFIG_OUTPUT_ROOT_DIR}")
  elseif(fhicl4_NOARCH)
    set(config_root "${fhicl4_DATA_ROOT_DIR}")
  else()
    set(config_root "${fhicl4_LIBRARY_DIR}")
  endif()
  set(fhicl4_CONFIG_DIR "${config_root}/fhicl4/cmake")
  set(fhiclcpp4_CONFIG_DIR "${config_root}/fhiclcpp4/cmake")
  configure_package_config_file(
    fhiclcpp4Config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/genConfig/fhiclcpp4Config.cmake
    INSTALL_DESTINATION "${fhiclcpp4_CONFIG_DIR}"
    PATH_VARS fhicl4_CONFIG_DIR
  )
  install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/genConfig/fhiclcpp4Config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/fhiclcpp4ConfigVersion.cmake
    DESTINATION "${fhiclcpp4_CONFIG_DIR}"
  )
endfunction()
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.19)
  cmake_language(DEFER CALL configure_fhiclcpp4_install_package)
else()
  configure_fhiclcpp4_install_package()
endif()
set(fhicl4_CONFIG_DIR ".")
configure_package_config_file(
  fhiclcpp4Config.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/fhiclcpp4Config.cmake
  INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}"
  INSTALL_DESTINATION "."
  PATH_VARS fhicl4_CONFIG_DIR
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/fhiclcpp4ConfigVersion.cmake
  VERSION ${PROJECT_VERSION} COMPATIBILITY AnyNewerVersion
)
