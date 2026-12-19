if(NOT TARGET fhicl4_xxhash)
  find_library(fhicl4_XXHASH_LIBRARY NAMES xxhash)
  if(NOT fhicl4_XXHASH_LIBRARY)
    set(fhicl4_XXHASH_LIBRARY fhicl4_xxhash_missing::xxhash)
  endif()
  add_library(fhicl4_xxhash INTERFACE IMPORTED GLOBAL)
  set_target_properties(fhicl4_xxhash PROPERTIES
    INTERFACE_LINK_LIBRARIES "${fhicl4_XXHASH_LIBRARY}"
  )
endif()
