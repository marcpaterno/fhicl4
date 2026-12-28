#ifndef FHICL4_TYPES_DETAIL_OPTIONAL_PARAMETER_MESSAGE_H
#define FHICL4_TYPES_DETAIL_OPTIONAL_PARAMETER_MESSAGE_H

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

#endif // FHICL4_TYPES_DETAIL_OPTIONAL_PARAMETER_MESSAGE_H

// Local variables:
// mode: c++
// End:
