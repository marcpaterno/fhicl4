#ifndef fhiclcpp4_detail_canonical_value_h
#define fhiclcpp4_detail_canonical_value_h

#include <string>
#include <string_view>

namespace fhicl4::detail {
  // Append the canonical representation on success. Reject invalid input.
  bool canonical_number(std::string_view input, std::string& result);
  bool canonical_string(std::string_view input, std::string& result);

  // Decode a double-quoted string's interior (without its delimiters).
  std::string unescape(std::string_view input);
}

#endif
