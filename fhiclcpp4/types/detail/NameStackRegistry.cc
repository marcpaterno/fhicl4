#include "fhiclcpp4/types/detail/NameStackRegistry.h"
#include "fhiclcpp4/exception.h"

#include <numeric>
#include <regex>

namespace {
  std::regex const re_sequence_element{R"(\[\d+\])"};
}

namespace fhicl4 {
  std::string
  NameStackRegistry::full_key(std::string const& name)
  {
    if (name.empty()) {
      throw exception{error::other, "NameStackRegistry::full_key"}
        << "Cannot insert empty name into 'NameStackRegistry'.\n";
    }

    auto& names = instance_().names_;
    if (names.empty() || std::regex_match(name, re_sequence_element)) {
      names.emplace_back(name);
    } else {
      names.emplace_back("." + name);
    }
    return std::accumulate(names.begin(), names.end(), std::string{});
  }

  void
  NameStackRegistry::end_of_ctor()
  {
    instance_().names_.pop_back();
  }

  void
  NameStackRegistry::clear()
  {
    instance_().names_.clear();
  }

  bool
  NameStackRegistry::empty()
  {
    return instance_().names_.empty();
  }

  std::string
  NameStackRegistry::current()
  {
    return instance_().names_.back();
  }

  NameStackRegistry&
  NameStackRegistry::instance_()
  {
    static thread_local NameStackRegistry registry;
    return registry;
  }
}
