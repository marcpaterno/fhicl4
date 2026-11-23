#include "fhiclcpp4/types/Name.h"

#include <regex>

namespace {
  std::regex const re{"\\[|\\]"};
}

namespace fhicl4 {
  std::string
  get_regex_replace_str(std::string const& str)
  {
    return std::regex_replace(str, re, "\\$&");
  }
}
