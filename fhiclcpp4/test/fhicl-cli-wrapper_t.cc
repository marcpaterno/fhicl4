#include "tools/fhicl_dump_main.h"
#include "tools/fhicl_get_main.h"

#include <iostream>
#include <string_view>
#include <vector>

int
main(int argc, char** argv)
{
  if (argc < 2) {
    std::cerr << "Usage: fhicl-cli-wrapper_t <dump|get> [args...]\n";
    return 2;
  }

  std::string_view const mode{argv[1]};
  if (mode != "dump" && mode != "get") {
    std::cerr << "Unknown wrapper mode: " << mode << '\n';
    return 2;
  }

  std::vector<char const*> forwarded;
  forwarded.reserve(static_cast<std::size_t>(argc - 1));
  forwarded.push_back(mode == "dump" ? "fhicl-dump" : "fhicl-get");
  for (int i = 2; i < argc; ++i) {
    forwarded.push_back(argv[i]);
  }

  auto const forwarded_argc = static_cast<int>(forwarded.size());
  if (mode == "dump") {
    return fhicl4::fhicl_dump_main(forwarded_argc, forwarded.data(), nullptr);
  }
  return fhicl4::fhicl_get_main(forwarded_argc, forwarded.data(), nullptr);
}
