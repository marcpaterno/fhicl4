// ======================================================================
//
// ParameterSetID
//
// ======================================================================

#include "fhiclcpp4/ParameterSetID.h"
#include "fhiclcpp4/exception.h"

#include <iomanip>
#include <sstream>
#include <utility>

using namespace fhicl4;
using namespace std;

ParameterSetID::ParameterSetID() noexcept : valid_{false}, id_{} {}

ParameterSetID::ParameterSetID(ParameterSet const& ps) : valid_{false}, id_{}
{
  reset(ps);
}

ParameterSetID::ParameterSetID(std::string const& id)
  : valid_{id.size() == max_str_size()}, id_{}
{
  if (valid_) {
    auto const hex_digit = [](char c) -> int {
      if (c >= '0' && c <= '9')
        return c - '0';
      if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
      if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
      return -1;
    };
    for (size_t i = 0, e = id_.size(); i != e; ++i) {
      auto const high = hex_digit(id[i * 2]);
      auto const low = hex_digit(id[i * 2 + 1]);
      if (high < 0 || low < 0) {
        throw exception{error::parse_error}
          << "Attempt to construct ParameterSetID from inappropriate input: "
          << id << ".\n";
      }
      id_[i] = static_cast<unsigned char>((high << 4) | low);
    }
  } else if (!id.empty()) {
    throw fhicl4::exception{error::parse_error}
      << "Attempt to construct ParameterSetID from inappropriate input: " << id
      << ".\n";
  }
}

// ----------------------------------------------------------------------

bool
ParameterSetID::is_valid() const noexcept
{
  return valid_;
}

string
ParameterSetID::to_string() const
{
  std::ostringstream oss;
  oss << std::hex << std::setfill('0');
  // The range-for loop performs an implicit cast from 'unsigned char'
  // to 'unsigned int'.
  for (unsigned int const num : id_) {
    oss << std::setw(2) << num;
  }
  return oss.str();
}

// ----------------------------------------------------------------------

void
ParameterSetID::invalidate() noexcept
{
  valid_ = false;
  id_ = {};
}

void
ParameterSetID::swap(ParameterSetID& other)
{
  id_.swap(other.id_);
  std::swap(valid_, other.valid_);
}

// ----------------------------------------------------------------------

bool
ParameterSetID::operator==(ParameterSetID const& other) const noexcept
{
  return id_ == other.id_;
}

bool
ParameterSetID::operator!=(ParameterSetID const& other) const noexcept
{
  return id_ != other.id_;
}

bool
ParameterSetID::operator<(ParameterSetID const& other) const noexcept
{
  return id_ < other.id_;
}

bool
ParameterSetID::operator>(ParameterSetID const& other) const noexcept
{
  return id_ > other.id_;
}

bool
ParameterSetID::operator<=(ParameterSetID const& other) const noexcept
{
  return id_ <= other.id_;
}

bool
ParameterSetID::operator>=(ParameterSetID const& other) const noexcept
{
  return id_ >= other.id_;
}

// ----------------------------------------------------------------------

ostream&
fhicl4::operator<<(ostream& os, ParameterSetID const& psid)
{
  return os << psid.to_string();
}

// ======================================================================
