include(CetMakeLibrary)
include(CetRegisterExportSet)
include(InstallHeaders)
include(InstallSource)

include(${PROJECT_SOURCE_DIR}/cmake/xxhash-dependency.cmake)
find_path(fhicl4_XXHASH_INCLUDE_DIR NAMES xxhash.h)
if(NOT fhicl4_XXHASH_INCLUDE_DIR OR
   fhicl4_XXHASH_LIBRARY STREQUAL "fhicl4_xxhash_missing::xxhash")
  message(FATAL_ERROR "fhicl4 requires xxHash headers and library")
endif()
set_property(TARGET fhicl4_xxhash PROPERTY
  INTERFACE_INCLUDE_DIRECTORIES "${fhicl4_XXHASH_INCLUDE_DIR}")

find_package(FLEX REQUIRED)
find_package(BISON 3.8 REQUIRED)

BISON_TARGET(fhicl_parser
  ${CMAKE_CURRENT_SOURCE_DIR}/fhicl_parser.yy
  ${CMAKE_CURRENT_BINARY_DIR}/fhicl_parser.tab.cc
  DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/fhicl_parser.tab.h
  COMPILE_FLAGS "-Wall -Werror"
)

FLEX_TARGET(fhicl_scanner
  ${CMAKE_CURRENT_SOURCE_DIR}/fhicl_scanner.ll
  ${CMAKE_CURRENT_BINARY_DIR}/fhicl_scanner.cc
)

ADD_FLEX_BISON_DEPENDENCY(fhicl_scanner fhicl_parser)

# flex 2.6.4 emits misleadingly indented code when REJECT is used.
set_source_files_properties(
  ${CMAKE_CURRENT_BINARY_DIR}/fhicl_scanner.cc
  PROPERTIES COMPILE_OPTIONS "-Wno-misleading-indentation"
)
set_source_files_properties(
  ${BISON_fhicl_parser_OUTPUTS}
  ${FLEX_fhicl_scanner_OUTPUTS}
  PROPERTIES SKIP_LINTING ON
)

# The generated Flex/Bison headers land in the binary dir.
include_directories(${CMAKE_CURRENT_BINARY_DIR})

cet_make_library(HEADERS_TARGET WITH_STATIC_LIBRARY
  SOURCE
    coding.cc
    DatabaseSupport.cc
    detail/canonical_value.cc
    detail/demangle.cc
    detail/document_source.cc
    detail/encode_extended_value.cc
    detail/KeyAssembler.cc
    detail/ParameterSetImplHelpers.cc
    detail/PrettifierAnnotated.cc
    detail/Prettifier.cc
    detail/PrettifierPrefixAnnotated.cc
    detail/printing_helpers.cc
    detail/ValuePrinter.cc
    exception.cc
    extended_value.cc
    intermediate_table.cc
    ParameterSet.cc
    ParameterSetID.cc
    ParameterSetIDDigest.cc
    ParameterSetRegistry.cc
    Protection.cc
    parse_bison.cc
    unit_system.cc
    ${BISON_fhicl_parser_OUTPUTS}
    ${FLEX_fhicl_scanner_OUTPUTS}
  LIBRARIES
    PUBLIC
      Boost::headers
    PRIVATE
      fhicl4_xxhash
)

target_compile_features(fhiclcpp4 PUBLIC cxx_std_23)
if(TARGET fhiclcpp4S)
  target_compile_features(fhiclcpp4S PUBLIC cxx_std_23)
  set_target_properties(fhiclcpp4S PROPERTIES EXPORT_COMPILE_COMMANDS OFF)
endif()

install_headers(SUBDIRS detail BASENAME_EXCLUDES
  FHiCLDriver.h fhicl_parser.tab.h location.hh)
install_source(SUBDIRS detail)

add_subdirectory(types)

if(FHICL4_ENABLE_MP_UNITS)
  add_subdirectory(mp_units)
endif()

if (BUILD_TESTING)
  add_subdirectory(test)
endif()
