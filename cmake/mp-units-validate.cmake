include_guard(GLOBAL)

function(fhicl4_validate_mp_units expected_std_format)
  if(NOT TARGET mp-units::core)
    message(FATAL_ERROR
      "fhiclcpp4::mp_units requires imported target mp-units::core (mp-units >= 2.5.0)")
  endif()

  set(_defs "")
  foreach(_prop IN ITEMS INTERFACE_COMPILE_DEFINITIONS COMPILE_DEFINITIONS)
    get_target_property(_val mp-units::core ${_prop})
    if(_val AND NOT _val STREQUAL "_val-NOTFOUND")
      list(APPEND _defs ${_val})
    endif()
  endforeach()

  set(_found_std_format "")
  foreach(_def IN LISTS _defs)
    if(_def MATCHES "^MP_UNITS_API_STD_FORMAT=(.+)$")
      set(_raw "${CMAKE_MATCH_1}")
      if(_raw MATCHES "^\\$<BOOL:(.+)>$")
        set(_raw "${CMAKE_MATCH_1}")
      endif()
      string(TOUPPER "${_raw}" _raw_upper)
      if(_raw_upper MATCHES "^(1|ON|TRUE|YES)$")
        set(_found_std_format "1")
      elseif(_raw_upper MATCHES "^(0|OFF|FALSE|NO)$")
        set(_found_std_format "0")
      else()
        message(FATAL_ERROR
          "fhiclcpp4::mp_units: unrecognized MP_UNITS_API_STD_FORMAT value '${_def}' on mp-units::core")
      endif()
    endif()
  endforeach()

  if(expected_std_format)
    set(_expected_num "1")
    set(_expected_desc "C++23 <format> (MP_UNITS_API_STD_FORMAT=1)")
  else()
    set(_expected_num "0")
    set(_expected_desc "fmt (MP_UNITS_API_STD_FORMAT=0)")
  endif()

  if(_found_std_format STREQUAL "")
    message(FATAL_ERROR
      "fhiclcpp4::mp_units: mp-units::core does not export MP_UNITS_API_STD_FORMAT "
      "in INTERFACE_COMPILE_DEFINITIONS; expected ${_expected_desc}")
  elseif(NOT _found_std_format STREQUAL _expected_num)
    message(FATAL_ERROR
      "fhiclcpp4::mp_units: formatting backend mismatch: fhicl4 is configured for "
      "${_expected_desc}, but mp-units::core defines MP_UNITS_API_STD_FORMAT=${_found_std_format}. "
      "Mixed <format>/fmt builds are disallowed; build fhicl4 and mp-units with the same formatting backend.")
  endif()

  set(_contract_defs ${_defs})
  foreach(_ctgt IN ITEMS mp-units::mp-units-contracts mp-units-contracts)
    if(TARGET ${_ctgt})
      foreach(_prop IN ITEMS INTERFACE_COMPILE_DEFINITIONS COMPILE_DEFINITIONS)
        get_target_property(_cval ${_ctgt} ${_prop})
        if(_cval AND NOT _cval STREQUAL "_cval-NOTFOUND")
          list(APPEND _contract_defs ${_cval})
        endif()
      endforeach()
    endif()
  endforeach()

  set(_found_contracts "")
  foreach(_def IN LISTS _contract_defs)
    if(_def MATCHES "^MP_UNITS_API_CONTRACTS=(.+)$")
      set(_craw "${CMAKE_MATCH_1}")
      if(_craw MATCHES "^\\$<BOOL:(.+)>$")
        set(_craw "${CMAKE_MATCH_1}")
      endif()
      string(TOUPPER "${_craw}" _found_contracts)
    endif()
  endforeach()
  if(_found_contracts STREQUAL "")
    message(FATAL_ERROR
      "fhiclcpp4::mp_units: mp-units::core does not export MP_UNITS_API_CONTRACTS "
      "in INTERFACE_COMPILE_DEFINITIONS; expected MP_UNITS_API_CONTRACTS=NONE (0).")
  elseif(NOT _found_contracts STREQUAL "0" AND NOT _found_contracts STREQUAL "NONE")
    message(FATAL_ERROR
      "fhiclcpp4::mp_units requires mp-units configured with MP_UNITS_API_CONTRACTS=NONE (0), "
      "but found MP_UNITS_API_CONTRACTS=${_found_contracts} (gsl-lite and ms-gsl are not permitted).")
  endif()
endfunction()
