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
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
include(CTest)

# Installed dependencies may live outside the system loader's search path.
option(CMAKE_INSTALL_RPATH_USE_LINK_PATH "Include dependency library directories in the install RPATH" ON)
option(FHICL4_ENABLE_MP_UNITS "Enable optional fhicl4::mp_units header-only integration target" OFF)
option(FHICL4_MP_UNITS_STD_FORMAT "Use C++23 <format> (ON, MP_UNITS_API_STD_FORMAT=1) instead of fmt (OFF, MP_UNITS_API_STD_FORMAT=0) for fhicl4::mp_units" ON)

include(CetCMakeEnv)
include(SetCompilerFlags)
include(CetCMakeConfig)

cet_cmake_env()

cet_set_compiler_flags(DIAGS VIGILANT DWARF_VER 4
  WERROR
  NO_UNDEFINED
  EXTRA_FLAGS -pedantic
)

cet_report_compiler_flags(REPORT_THRESHOLD VERBOSE)

find_package(Boost CONFIG REQUIRED COMPONENTS headers program_options EXPORT)

if(FHICL4_ENABLE_MP_UNITS)
  find_package(mp-units 2.5.0 CONFIG REQUIRED)
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/mp-units-validate.cmake")
  fhicl4_validate_mp_units("${FHICL4_MP_UNITS_STD_FORMAT}")
  if(FHICL4_MP_UNITS_STD_FORMAT)
    set(FHICL4_MP_UNITS_STD_FORMAT_BOOL "ON")
  else()
    set(FHICL4_MP_UNITS_STD_FORMAT_BOOL "OFF")
  endif()
endif()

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
add_subdirectory(fhicl4)
add_subdirectory(tools)

# packaging utility
set(fhicl4_CONFIG_POST_DEPS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/xxhash-dependency.cmake")
set(fhicl4_CONFIG_POST_TARGETS "")
if(FHICL4_ENABLE_MP_UNITS)
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mp-units-deps.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/genConfig/mp-units-deps.cmake"
    @ONLY
  )
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mp-units-config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/genConfig/mp-units-config.cmake"
    @ONLY
  )
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mp-units-validate.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/mp-units-validate.cmake"
    COPYONLY
  )
  export(EXPORT fhicl4_mp_units
    FILE "${CMAKE_CURRENT_BINARY_DIR}/fhicl4Targets_mp_units.cmake"
    NAMESPACE fhicl4::
  )
  list(APPEND fhicl4_CONFIG_POST_DEPS
    "${CMAKE_CURRENT_BINARY_DIR}/genConfig/mp-units-deps.cmake")
  set(fhicl4_CONFIG_POST_TARGETS
    CONFIG_POST_TARGETS "${CMAKE_CURRENT_BINARY_DIR}/genConfig/mp-units-config.cmake")
endif()

cet_cmake_config(
  CONFIG_POST_DEPS ${fhicl4_CONFIG_POST_DEPS}
  ${fhicl4_CONFIG_POST_TARGETS}
)

if(FHICL4_ENABLE_MP_UNITS)
  function(configure_fhicl4_mp_units_install)
    # Match the location selected by cet_cmake_config, including older cetmodules.
    if(DEFINED fhicl4_CONFIG_OUTPUT_ROOT_DIR)
      set(config_root "${fhicl4_CONFIG_OUTPUT_ROOT_DIR}")
    elseif(fhicl4_NOARCH)
      set(config_root "${fhicl4_DATA_ROOT_DIR}")
    else()
      set(config_root "${fhicl4_LIBRARY_DIR}")
    endif()
    set(fhicl4_CONFIG_DIR "${config_root}/fhicl4/cmake")
    install(EXPORT fhicl4_mp_units
      DESTINATION "${fhicl4_CONFIG_DIR}"
      FILE fhicl4Targets_mp_units.cmake
      NAMESPACE fhicl4::
    )
    install(FILES
      "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mp-units-validate.cmake"
      DESTINATION "${fhicl4_CONFIG_DIR}"
    )
  endfunction()
  cmake_language(DEFER CALL configure_fhicl4_mp_units_install)
endif()
