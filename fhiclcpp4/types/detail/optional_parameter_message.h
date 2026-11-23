#ifndef fhiclcpp4_types_detail_optional_parameter_message_h
#define fhiclcpp4_types_detail_optional_parameter_message_h

namespace fhicl4::detail {
  inline std::string
  optional_parameter_message(bool const with_comment = true)
  {
    std::string result;
    if (with_comment) {
      result += "## ";
    }
    result += "Any parameters prefaced with '#' are optional.";
    return result;
  }
}

#endif /* fhiclcpp4_types_detail_optional_parameter_message_h */

// Local variables:
// mode: c++
// End:
