#ifndef TOOLS_FHICL_DUMP_MAIN_H
#define TOOLS_FHICL_DUMP_MAIN_H

namespace fhicl4 {
  class unit_system;

  int fhicl_dump_main(int argc,
                      char const* const* argv,
                      unit_system const* preloaded_units = nullptr);
}

#endif // TOOLS_FHICL_DUMP_MAIN_H

// Local Variables:
// mode: c++
// End:
