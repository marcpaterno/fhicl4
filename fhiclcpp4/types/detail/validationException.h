#ifndef FHICLCPP4_TYPES_DETAIL_VALIDATIONEXCEPTION_H
#define FHICLCPP4_TYPES_DETAIL_VALIDATIONEXCEPTION_H

#include <exception>
#include <string>

namespace fhicl4::detail {
  class validationException : public std::exception {
  public:
    validationException(std::string msg) : msg_{std::move(msg)} {}
    char const*
    what() const noexcept override
    {
      return msg_.c_str();
    }

  private:
    std::string msg_;
  };
}

#endif // FHICLCPP4_TYPES_DETAIL_VALIDATIONEXCEPTION_H

// Local variables:
// mode:c++
// End:
