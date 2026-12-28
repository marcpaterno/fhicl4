#ifndef FHICLCPP4_DETAIL_STRING_HELPERS_H
#define FHICLCPP4_DETAIL_STRING_HELPERS_H

#include <regex>
#include <string>
#include <string_view>
#include <vector>

namespace fhicl4::detail {
  inline std::vector<std::string>
  split_by_regex(std::string const& input, std::regex const& delimiter)
  {
    return {
      std::sregex_token_iterator{input.begin(), input.end(), delimiter, -1},
      std::sregex_token_iterator{}};
  }

  inline std::vector<std::string>
  split_by_regex(std::string const& input, std::string const& delimiter)
  {
    return split_by_regex(input, std::regex{delimiter});
  }

  inline std::string
  trim_right_copy(std::string_view input, std::string_view chars = " ")
  {
    auto const last = input.find_last_not_of(chars);
    return last == input.npos ? std::string{} :
                                std::string{input.substr(0, last + 1)};
  }
}

#endif // FHICLCPP4_DETAIL_STRING_HELPERS_H
