cmake_minimum_required(VERSION 3.24)

find_package(cetmodules 4 CONFIG REQUIRED)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  list(APPEND CMAKE_PROJECT_TOP_LEVEL_INCLUDES CetProvideDependency)
  list(REMOVE_DUPLICATES CMAKE_PROJECT_TOP_LEVEL_INCLUDES)
endif()
project(fhicl4 VERSION 4.19.02 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)

# Installed dependencies may live outside the system loader's search path.
option(CMAKE_INSTALL_RPATH_USE_LINK_PATH "Include dependency library directories in the install RPATH" ON)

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

find_package(Boost CONFIG REQUIRED COMPONENTS headers program_options EXPORT)

if(APPLE)
  set(fhicl4_loader_origin "@loader_path")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(fhicl4_loader_origin "$ORIGIN")
endif()
if(DEFINED fhicl4_loader_origin)
  # Installed libraries can resolve other FHiCL libraries in the same directory.
  list(APPEND CMAKE_INSTALL_RPATH "${fhicl4_loader_origin}")
endif()

# source code
add_subdirectory(fhiclcpp4)
add_subdirectory(tools)

# packaging utility
cet_cmake_config(CONFIG_POST_DEPS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/xxhash-dependency.cmake")

include(CMakePackageConfigHelpers)
function(configure_fhiclcpp4_install_package)
  # Match the location selected by cet_cmake_config, including older cetmodules.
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
cmake_language(DEFER CALL configure_fhiclcpp4_install_package)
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
