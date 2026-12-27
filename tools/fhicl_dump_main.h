#ifndef tools_fhicl_dump_main_h
#define tools_fhicl_dump_main_h

namespace fhicl4 {
  class unit_system;

  int fhicl_dump_main(int argc,
                      char const* const* argv,
                      unit_system const* preloaded_units = nullptr);
}

#endif /* tools_fhicl_dump_main_h */

// Local Variables:
// mode: c++
// End:
