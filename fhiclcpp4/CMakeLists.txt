include(CetMakeLibrary)
include(CetRegisterExportSet)
include(InstallHeaders)
include(InstallSource)

find_package(Boost REQUIRED EXPORT)

find_package(FLEX REQUIRED)
find_package(BISON REQUIRED)

BISON_TARGET(fhicl_parser
  ${CMAKE_CURRENT_SOURCE_DIR}/fhicl_parser.yy
  ${CMAKE_CURRENT_BINARY_DIR}/fhicl_parser.tab.cc
  DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/fhicl_parser.tab.h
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
    make_ParameterSet.cc
    ParameterSet.cc
    ParameterSetID.cc
    ParameterSetIDDigest.cc
    ParameterSetRegistry.cc
    parse_shims_opts.cc
    Protection.cc
    parse_bison.cc
    ${BISON_fhicl_parser_OUTPUTS}
    ${FLEX_fhicl_scanner_OUTPUTS}
  LIBRARIES
    PUBLIC
      Boost::headers
)

install_headers(SUBDIRS detail BASENAME_EXCLUDES parse_bison.h
  FHiCLDriver.h fhicl_parser.tab.h location.hh tokens.h parse_shims.h)
install_source(SUBDIRS detail BASENAME_EXCLUDES parse_bison.h parse.cc)

add_subdirectory(types)

if (BUILD_TESTING)
  add_subdirectory(test)
endif()
