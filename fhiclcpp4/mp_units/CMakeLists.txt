include(InstallHeaders)

add_library(fhiclcpp4_mp_units INTERFACE)
add_library(fhiclcpp4::mp_units ALIAS fhiclcpp4_mp_units)

set_target_properties(fhiclcpp4_mp_units PROPERTIES EXPORT_NAME mp_units)
target_compile_features(fhiclcpp4_mp_units INTERFACE cxx_std_23)
target_include_directories(fhiclcpp4_mp_units
  INTERFACE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${fhicl4_INCLUDE_DIR}>
)
target_link_libraries(fhiclcpp4_mp_units
  INTERFACE
    fhiclcpp4::fhiclcpp4
    mp-units::mp-units
)

install(TARGETS fhiclcpp4_mp_units EXPORT fhicl4_mp_units)
install_headers(SUBDIRS detail)
