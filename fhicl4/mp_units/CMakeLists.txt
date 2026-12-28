include(InstallHeaders)

add_library(fhicl4_mp_units INTERFACE)
add_library(fhicl4::mp_units ALIAS fhicl4_mp_units)

set_target_properties(fhicl4_mp_units PROPERTIES EXPORT_NAME mp_units)
target_compile_features(fhicl4_mp_units INTERFACE cxx_std_23)
target_include_directories(fhicl4_mp_units
  INTERFACE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${fhicl4_INCLUDE_DIR}>
)
target_link_libraries(fhicl4_mp_units
  INTERFACE
    fhicl4::fhicl4
    mp-units::mp-units
)

install(TARGETS fhicl4_mp_units EXPORT fhicl4_mp_units)
install_headers(SUBDIRS detail)
