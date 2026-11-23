// ======================================================================
//
// exception
//
// ======================================================================

#include "fhiclcpp4/exception.h"

#include <cctype>

// ----------------------------------------------------------------------

fhicl4::exception::exception(error const code)
  : code_{code}, categories_{codeToString(code)}
{}

fhicl4::exception::exception(error const code, std::string const& message)
  : exception{code}
{
  message_ << message;
  if (!message.empty() &&
      !std::isspace(static_cast<unsigned char>(message.back())))
    message_ << ' ';
}

fhicl4::exception::exception(error const code,
                             std::string const& message,
                             exception const& cause)
  : exception{code}
{
  if (!message.empty())
    message_ << message << '\n';
  categories_.insert(
    categories_.end(), cause.history().begin(), cause.history().end());
  message_ << cause;
}

fhicl4::exception::exception(exception const& other)
  : std::exception{other}, code_{other.code_}, categories_{other.categories_}
{
  message_ << other.message_.str();
}

char const*
fhicl4::exception::what() const noexcept
try {
  what_ = explain_self();
  return what_.c_str();
}
catch (...) {
  return categories_.front().c_str();
}

std::string
fhicl4::exception::explain_self() const
{
  auto const& label = categories_.front();
  std::string result = "---- " + label + " BEGIN\n  ";
  auto const body = message_.view();
  for (std::size_t i = 0; i < body.size(); ++i) {
    result += body[i];
    if (body[i] == '\n' && i + 1 != body.size())
      result += "  ";
  }
  if (!result.ends_with('\n'))
    result += '\n';
  return result + "---- " + label + " END\n";
}

std::ostream&
fhicl4::operator<<(std::ostream& os, exception const& e)
{
  return os << e.explain_self();
}

std::string
fhicl4::exception::codeToString(error const code)
{
  switch (code) {
  case cant_find:
    return "Can't find key";
  case cant_happen:
    return "Can't happen";
  case cant_insert:
    return "Can't insert key";
  case number_is_too_large:
    return "Excessive value";
  case parse_error:
    return "Parse error";
  case type_mismatch:
    return "Type mismatch";
  case protection_violation:
    return "Protection violation";
  case cant_open_db:
    return "Can't open DB";
  case sql_error:
    return "SQL error";
  case unimplemented:
    return "Unimplemented feature";
  case other:
    return "Other error";
  default:
    return "Unknown code";
  }
}

// ======================================================================
