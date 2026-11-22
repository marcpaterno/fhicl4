cmake_minimum_required(VERSION 3.18.2 FATAL_ERROR)

find_package(cetmodules 2.13.00 REQUIRED)
project(fhiclcpp VERSION 4.19.02 LANGUAGES CXX)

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

find_package(Boost COMPONENTS program_options REQUIRED EXPORT)
find_package(SQLite3 REQUIRED)

# source code
add_subdirectory(fhiclcpp)
add_subdirectory(tools)

# packaging utility
cet_cmake_config()
