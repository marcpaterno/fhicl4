#include "fhiclcpp4/types/detail/MaybeDisplayParent.h"
#include "fhiclcpp4/detail/string_helpers.h"

#include <regex>

namespace {
  std::regex const re_dot{"\\."};
  std::regex const re_index{"\\[(\\d+)\\]"};
}

namespace fhicl4::detail {

  std::vector<std::string>
  MaybeDisplayParent::get_parents(std::string const& k)
  {
    std::vector<std::string> parents;
    for (auto const& key : split_by_regex(k, re_dot))
      for (auto const& token :
           split_by_regex(std::regex_replace(key, re_index, ",$1"), ","))
        parents.push_back(token);

    // Skip first key, which is something like "<some_label>" in the context
    // whenever this function is called.
    return std::vector<std::string>(parents.begin() + 1, parents.end());
  }
}
