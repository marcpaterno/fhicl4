#include "fhiclcpp4/test/test_unit_catalog.h"
#include "tools/fhicl_dump_main.h"
#include "tools/fhicl_get_main.h"

#include <iostream>
#include <string_view>
#include <vector>

int
main(int argc, char** argv)
{
  if (argc < 2) {
    std::cerr << "Usage: fhicl-cli-wrapper_t "
                 "<dump|get|dump-mev|get-mev|dump-gev|get-gev> [args...]\n";
    return 2;
  }

  std::string_view const mode{argv[1]};
  bool const is_dump =
    (mode == "dump" || mode == "dump-mev" || mode == "dump-gev");
  bool const is_get = (mode == "get" || mode == "get-mev" || mode == "get-gev");
  if (!is_dump && !is_get) {
    std::cerr << "Unknown wrapper mode: " << mode << '\n';
    return 2;
  }

  fhicl4::unit_system const* preloaded = nullptr;
  static fhicl4::unit_system const mev_catalog =
    fhicl4_test::make_hep_catalog(false);
  static fhicl4::unit_system const gev_catalog =
    fhicl4_test::make_hep_catalog(true);
  if (mode == "dump-mev" || mode == "get-mev") {
    preloaded = &mev_catalog;
  } else if (mode == "dump-gev" || mode == "get-gev") {
    preloaded = &gev_catalog;
  }

  std::vector<char const*> forwarded;
  forwarded.reserve(static_cast<std::size_t>(argc - 1));
  forwarded.push_back(is_dump ? "fhicl-dump" : "fhicl-get");
  for (int i = 2; i < argc; ++i) {
    forwarded.push_back(argv[i]);
  }

  auto const forwarded_argc = static_cast<int>(forwarded.size());
  if (is_dump) {
    return fhicl4::fhicl_dump_main(forwarded_argc, forwarded.data(), preloaded);
  }
  return fhicl4::fhicl_get_main(forwarded_argc, forwarded.data(), preloaded);
}
