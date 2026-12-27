# ======================================================================
# Tests for optional fhiclcpp4::mp_units target.
# ======================================================================

cet_make_library(LIBRARY_NAME fhicl4_test_mp_units_catalog
  NO_INSTALL
  SOURCE test_mp_units_catalog.cc
  LIBRARIES
    PUBLIC
      fhiclcpp4::mp_units
      fhiclcpp4::types
      fhiclcpp4::fhiclcpp4
)

foreach(test IN ITEMS
    mp_units_catalog_t
    mp_units_typed_config_t
    mp_units_extern_template_t
)
  cet_test(${test} USE_CATCH2_MAIN
    LIBRARIES PRIVATE
      fhicl4_test_mp_units_catalog
      fhiclcpp4::mp_units
      fhiclcpp4::types
      fhiclcpp4::fhiclcpp4
  )
endforeach()

if(BUILD_SHARED_LIBS)
  cet_make_library(LIBRARY_NAME fhicl4_test_mp_units_mev_plugin
    NO_INSTALL
    SOURCE mp_units_mev_plugin.cc
    LIBRARIES PRIVATE
      fhicl4_test_mp_units_catalog
      fhiclcpp4::mp_units
      fhiclcpp4::fhiclcpp4
  )
  cet_make_library(LIBRARY_NAME fhicl4_test_mp_units_gev_plugin
    NO_INSTALL
    SOURCE mp_units_gev_plugin.cc
    LIBRARIES PRIVATE
      fhicl4_test_mp_units_catalog
      fhiclcpp4::mp_units
      fhiclcpp4::fhiclcpp4
  )
  cet_test(mp_units_cli_t USE_CATCH2_MAIN
    LIBRARIES PRIVATE
      fhicl4_test_mp_units_catalog
      fhiclcpp4::mp_units
      fhiclcpp4::fhiclcpp4
    TEST_PROPERTIES ENVIRONMENT
      "FHICL_DUMP_EXEC=$<TARGET_FILE:fhicl-dump>;FHICL_GET_EXEC=$<TARGET_FILE:fhicl-get>;FHICL_MP_UNITS_MEV_PLUGIN=$<TARGET_FILE:fhicl4_test_mp_units_mev_plugin>;FHICL_MP_UNITS_GEV_PLUGIN=$<TARGET_FILE:fhicl4_test_mp_units_gev_plugin>"
  )
  add_dependencies(mp_units_cli_t
    fhicl-dump
    fhicl-get
    fhicl4_test_mp_units_mev_plugin
    fhicl4_test_mp_units_gev_plugin
  )
endif()

# Ensure nested COMPILE_ONLY test projects locate mp-units (and fmt when
# MP_UNITS_API_STD_FORMAT=0) even if CMAKE_PREFIX_PATH is not exported.
set(_fhicl4_mp_units_test_prefixes "${mp-units_DIR}")
if(DEFINED fmt_DIR AND fmt_DIR)
  list(APPEND _fhicl4_mp_units_test_prefixes "${fmt_DIR}")
endif()
if(DEFINED Boost_DIR AND Boost_DIR)
  list(APPEND _fhicl4_mp_units_test_prefixes "${Boost_DIR}")
endif()
string(REPLACE ";" ":" _fhicl4_mp_units_test_prefix_env
  "${_fhicl4_mp_units_test_prefixes}")

function(fhicl4_add_mp_units_compile_fail_test name regex)
  cet_test(${name} COMPILE_ONLY
    LIBRARIES PRIVATE fhiclcpp4::mp_units
    TEST_PROPERTIES
      PASS_REGULAR_EXPRESSION "${regex}"
  )
  set_property(TEST ${name} APPEND PROPERTY ENVIRONMENT
    "FHICL4_COMPILE_ONLY_LOAD_MP_UNITS=1")
  set_property(TEST ${name} APPEND PROPERTY ENVIRONMENT_MODIFICATION
    "CMAKE_PREFIX_PATH=path_list_prepend:${_fhicl4_mp_units_test_prefix_env}")
endfunction()

# Negative compilation tests verifying 1-sentence static_assert diagnostics
# across Clang and GCC.
fhicl4_add_mp_units_compile_fail_test(bad_qty_add_t
  "Cannot add Quantities with incompatible physical dimensions or kinds")

fhicl4_add_mp_units_compile_fail_test(bad_qty_sub_t
  "Cannot subtract Quantities with incompatible physical dimensions or kinds")

fhicl4_add_mp_units_compile_fail_test(bad_qty_convert_t
  "Cannot convert Quantity: incompatible physical dimensions or quantity kinds")

fhicl4_add_mp_units_compile_fail_test(bad_qty_bare_ctor_t
  "Cannot construct a typed Quantity from a bare number")

fhicl4_add_mp_units_compile_fail_test(bad_qty_implicit_raw_t
  "Cannot implicitly convert a typed Quantity to a bare number")

fhicl4_add_mp_units_compile_fail_test(bad_qty_lossy_int_t
  "Cannot convert Quantity: conversion loses precision or truncates integer representation")

fhicl4_add_mp_units_compile_fail_test(bad_qty_lossy_unit_int_t
  "Cannot convert Quantity: conversion loses precision or truncates integer representation")

fhicl4_add_mp_units_compile_fail_test(bad_qty_compare_t
  "Cannot compare Quantities with incompatible physical dimensions or kinds")

fhicl4_add_mp_units_compile_fail_test(bad_qty_kind_add_t
  "Cannot add Quantities with incompatible physical dimensions or kinds")

fhicl4_add_mp_units_compile_fail_test(bad_qty_kind_sub_t
  "Cannot subtract Quantities with incompatible physical dimensions or kinds")

fhicl4_add_mp_units_compile_fail_test(bad_qty_kind_convert_t
  "Cannot convert Quantity: incompatible physical dimensions or quantity kinds")

fhicl4_add_mp_units_compile_fail_test(bad_qty_kind_in_t
  "Cannot convert Quantity via [.]in\\(unit\\): target unit has incompatible dimension or kind, or conversion is not value-preserving")

fhicl4_add_mp_units_compile_fail_test(bad_qty_kind_numval_t
  "Cannot extract [.]numerical_value_in\\(unit\\): target unit has incompatible dimension or kind, or conversion is not value-preserving")

fhicl4_add_mp_units_compile_fail_test(bad_qty_kind_compare_t
  "Cannot compare Quantities with incompatible physical dimensions or kinds")

fhicl4_add_mp_units_compile_fail_test(bad_qty_kind_order_t
  "Cannot order Quantities with incompatible physical dimensions or kinds")

fhicl4_add_mp_units_compile_fail_test(bad_qty_kind_cast_uncalibrated_t
  "Cannot kind_cast Quantity: source and target do not share the same underlying physical dimension")
