include(CetMake)
include(CetTest)

find_package(Catch2 3 CONFIG REQUIRED)
find_package(TBB CONFIG REQUIRED)

# cetmodules 4.02.00 and 4.02.01 split DATAFILES into wrapper arguments.
if (cetmodules_VERSION VERSION_EQUAL 4.02.00 OR cetmodules_VERSION VERSION_EQUAL 4.02.01)
  set(CET_TEST_WRAPPER /bin/bash
    "${CMAKE_CURRENT_SOURCE_DIR}/cet-test-datafiles-wrapper.sh"
    $<TARGET_FILE:cetmodules::cet_exec_test>)
endif()

cet_enable_asserts()

cet_test_env("FHICL_FILE_PATH=.")

# RunAndCompare expects a filter command even for byte-for-byte comparisons.
set(fhicl_exact_output_filter cat)

# Put everything in a different export set.
cet_register_export_set(SET_NAME Testing NAMESPACE fhiclcpp4_test SET_DEFAULT)

add_subdirectory(types)

if(FHICL4_ENABLE_MP_UNITS)
  add_subdirectory(mp_units)
endif()

cet_test(dotted_names USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
cet_test(exception_t USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
cet_test(hex_test LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)

cet_test(PSetSample INSTALL_EXAMPLE INSTALL_SOURCE
  LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  DATAFILES Sample.cfg
)
cet_test(PSetTest LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
cet_test(ParameterSet_t USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  TEST_PROPERTIES
  ENVIRONMENT FHICL_FILE_PATH=${CMAKE_CURRENT_SOURCE_DIR})
cet_test(printing_helpers_t LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)

cet_test(get_sequence_elements_t USE_CATCH2_MAIN
  LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  TEST_PROPERTIES
  ENVIRONMENT FHICL_FILE_PATH=${CMAKE_CURRENT_SOURCE_DIR})

cet_test(get_via_t USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)

cet_test(equalTest USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
cet_test(failer_test USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  TEST_PROPERTIES ENVIRONMENT FHICL_FILE_PATH=${CMAKE_CURRENT_SOURCE_DIR})
cet_make_exec(NAME fhicl-config_t NO_INSTALL LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
cet_test(fhicl-expand_test.sh PREBUILT TEST_ARGS $<TARGET_FILE:fhicl-expand>)
cet_test(fhicl-expand_test_path.sh PREBUILT TEST_ARGS $<TARGET_FILE:fhicl-expand>)
cet_make_exec(NAME fhicl-cli-wrapper_t NO_INSTALL
  LIBRARIES PRIVATE fhiclcpp4::tools fhiclcpp4::fhiclcpp4)
set(fhicl_cli_test_env
  "FHICL_DUMP_EXEC=$<TARGET_FILE:fhicl-dump>;FHICL_EXPAND_EXEC=$<TARGET_FILE:fhicl-expand>;FHICL_GET_EXEC=$<TARGET_FILE:fhicl-get>;FHICL_CLI_WRAPPER_EXEC=$<TARGET_FILE:fhicl-cli-wrapper_t>")
set(fhicl_cli_test_deps fhicl-dump fhicl-expand fhicl-get fhicl-cli-wrapper_t)
if(BUILD_SHARED_LIBS)
  cet_make_library(LIBRARY_NAME fhicl_units_mev_plugin_testlib
    NO_INSTALL
    SOURCE fhicl_units_mev_plugin.cc
    LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  )
  cet_make_library(LIBRARY_NAME fhicl_units_gev_plugin_testlib
    NO_INSTALL
    SOURCE fhicl_units_gev_plugin.cc
    LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  )
  string(APPEND fhicl_cli_test_env
    ";FHICL_UNITS_MEV_PLUGIN=$<TARGET_FILE:fhicl_units_mev_plugin_testlib>"
    ";FHICL_UNITS_GEV_PLUGIN=$<TARGET_FILE:fhicl_units_gev_plugin_testlib>"
    ";FHICL_UNITS_NOSYM_PLUGIN=$<TARGET_FILE:fhiclcpp4>")
  list(APPEND fhicl_cli_test_deps
    fhicl_units_mev_plugin_testlib
    fhicl_units_gev_plugin_testlib)
endif()
cet_test(fhicl-cli-test USE_CATCH2_MAIN
  LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  TEST_PROPERTIES ENVIRONMENT "${fhicl_cli_test_env}")
if(BUILD_SHARED_LIBS)
  target_compile_definitions(fhicl-cli-test PRIVATE FHICL4_TEST_HAS_UNIT_PLUGINS)
endif()
add_dependencies(fhicl-cli-test ${fhicl_cli_test_deps})
cet_test(issue_0923_t.sh PREBUILT
  TEST_ARGS $<TARGET_FILE:fhicl-config_t>
  DATAFILES issue_0923_ref.txt
  DEPENDENCIES fhicl-config_t
  TEST_PROPERTIES
  ENVIRONMENT FHICL_FILE_PATH=${CMAKE_CURRENT_SOURCE_DIR})

cet_test(key_assembler_t USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
cet_test(parse_document_test USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  TEST_PROPERTIES ENVIRONMENT_MODIFICATION
    "search=unset:;FHICL_TEST_UNSET_LOOKUP_PATH=unset:")
cet_test(parse_value_string_test USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
cet_test(parameter_set_key_query_test USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
cet_test(binding_conformance_test USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
cet_test(to_indented_string_test USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
# The reference output contains a long double printed at 80-bit precision;
# platforms where long double is 64 bits (e.g. arm64) need their own reference.
include(CheckTypeSize)
check_type_size("long double" SIZEOF_LONG_DOUBLE LANGUAGE CXX)
if (SIZEOF_LONG_DOUBLE EQUAL 8)
  set(ref_suffix "-ld64")
else()
  set(ref_suffix "")
endif()

cet_test(to_indented_string_annotated_test LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  DATAFILES
    issue-7788/to_indented_string_annotated_test.fcl
    issue-7788/to_indented_string_annotated_prolog.fcl
  REF "${CMAKE_CURRENT_SOURCE_DIR}/issue-7788/to_indented_string_annotated_test-ref${ref_suffix}.txt"
  OUTPUT_FILTERS ${fhicl_exact_output_filter}
)
cet_test(to_indented_string_prefix_annotated_test LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  DATAFILES
    issue-7788/to_indented_string_annotated_test.fcl
    issue-7788/to_indented_string_annotated_prolog.fcl
  REF "${CMAKE_CURRENT_SOURCE_DIR}/to_indented_string_prefix_annotated_test-ref${ref_suffix}.txt"
  OUTPUT_FILTERS ${fhicl_exact_output_filter}
)
cet_test(to_string_test LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  TEST_PROPERTIES
  ENVIRONMENT FHICL_FILE_PATH=${CMAKE_CURRENT_SOURCE_DIR})
cet_test(to_tupleTypes_test LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  TEST_PROPERTIES
  ENVIRONMENT FHICL_FILE_PATH=${CMAKE_CURRENT_SOURCE_DIR})
cet_test(values_test USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
cet_test(unit_system_t USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
if(BUILD_SHARED_LIBS)
  cet_make_library(LIBRARY_NAME quantity_hidden_dso_testlib
    NO_INSTALL
    SOURCE quantity_hidden_dso.cc
    LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  )
  target_compile_options(quantity_hidden_dso_testlib PRIVATE -fvisibility=hidden)
  cet_test(quantity_value_t USE_CATCH2_MAIN
    LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4 quantity_hidden_dso_testlib
  )
  target_compile_definitions(quantity_value_t PRIVATE FHICL4_TEST_HAS_HIDDEN_DSO)
else()
  cet_test(quantity_value_t USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
endif()

cet_make_exec(NAME test_suite USE_CATCH2_MAIN NO_INSTALL LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)
file(GLOB testPass RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} "testFiles/pass/*_pass.fcl")
file(GLOB testFail RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} "testFiles/fail/*_fail.fcl")
foreach(test_file ${testPass})
  get_filename_component(test_file_stem ${test_file} NAME_WE)
  cet_test(${test_file_stem} HANDBUILT
           TEST_EXEC test_suite
           TEST_PROPERTIES ENVIRONMENT
             "FHICL_FILE_PATH=${CMAKE_CURRENT_SOURCE_DIR};TEST_FILE=${test_file};TEST_EXPECT_FAILURE=0"
  )
endforeach()
foreach(test_file ${testFail})
  get_filename_component(test_file_stem ${test_file} NAME_WE)
  cet_test(${test_file_stem} HANDBUILT
           TEST_EXEC test_suite
           TEST_PROPERTIES ENVIRONMENT
             "FHICL_FILE_PATH=${CMAKE_CURRENT_SOURCE_DIR};TEST_FILE=${test_file};TEST_EXPECT_FAILURE=1"
  )
endforeach()

cet_make_exec(NAME save-restore_t NO_INSTALL LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)

cet_test(save-restore-ab HANDBUILT
  TEST_EXEC save-restore_t
  TEST_ARGS ab.fcl
  DATAFILES issue-2737-fcl/ab.fcl
)

cet_test(save-restore-ba HANDBUILT
  TEST_EXEC save-restore_t
  TEST_ARGS ba.fcl
  DATAFILES issue-2737-fcl/ba.fcl
)

cet_test(intermediate_table_t USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)

cet_test(table_t_iterator_t USE_CATCH2_MAIN LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)

cet_test(seq_of_seq_t LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4)

cet_test(ParameterSetRegistry_t USE_CATCH2_MAIN
  TEST_ARGS "~[cold-start]"
  LIBRARIES PRIVATE
    fhiclcpp4::fhiclcpp4
    TBB::tbb
)

cet_test(ParameterSetRegistryColdStart_t HANDBUILT
  TEST_EXEC $<TARGET_FILE:ParameterSetRegistry_t>
  TEST_ARGS "[cold-start]"
)

# The test supplies reset(), so the production digest object is not pulled
# from the static archive. All registry and ParameterSet code is unchanged.
if(BUILD_SHARED_LIBS)
  set(fhicl4_collision_library fhiclcpp4S)
else()
  set(fhicl4_collision_library fhiclcpp4)
endif()
cet_test(ParameterSetRegistryCollision_t USE_CATCH2_MAIN
  LIBRARIES PRIVATE ${fhicl4_collision_library} TBB::tbb
)

cet_test(DatabaseSupport_t USE_CATCH2_MAIN
  LIBRARIES PRIVATE fhiclcpp4::fhiclcpp4
  DATAFILES testFiles/db_0.fcl testFiles/db_1.fcl testFiles/db_2.fcl
)

# Tests for facilities provided in the tools directory
cet_test(fhicl-get-test USE_CATCH2_MAIN
  LIBRARIES PRIVATE fhiclcpp4::tools fhiclcpp4::fhiclcpp4
  DATAFILES fhicl-get-t.fcl)
