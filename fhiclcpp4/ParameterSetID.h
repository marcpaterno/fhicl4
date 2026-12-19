#ifndef fhiclcpp4_ParameterSetID_h
#define fhiclcpp4_ParameterSetID_h

// ======================================================================
//
// ParameterSetID
//
// ======================================================================

#include "fhiclcpp4/fwd.h"

#include <array>
#include <cstddef>
#include <ostream>
#include <string>

namespace fhicl4 {
  std::ostream& operator<<(std::ostream&, ParameterSetID const&);
}

// ----------------------------------------------------------------------

class fhicl4::ParameterSetID {
public:
  // c'tor's:
  ParameterSetID() noexcept;
  explicit ParameterSetID(ParameterSet const&);
  explicit ParameterSetID(std::string const& id);

  // observers:
  bool is_valid() const noexcept;
  std::string to_string() const;
  static constexpr std::size_t max_str_size() noexcept;

  // mutators:
  void invalidate() noexcept;
  void reset(ParameterSet const&);
  void swap(ParameterSetID&);

  // comparators:
  bool operator==(ParameterSetID const&) const noexcept;
  bool operator!=(ParameterSetID const&) const noexcept;
  bool operator<(ParameterSetID const&) const noexcept;
  bool operator>(ParameterSetID const&) const noexcept;
  bool operator<=(ParameterSetID const&) const noexcept;
  bool operator>=(ParameterSetID const&) const noexcept;

private:
  using digest_type = std::array<unsigned char, 16>;
  bool valid_;
  digest_type id_;

}; // ParameterSetID

inline constexpr std::size_t
fhicl4::ParameterSetID::max_str_size() noexcept
{
  // Two hex digits per byte.
  return 2 * digest_type{}.size();
}

// ======================================================================

#endif /* fhiclcpp4_ParameterSetID_h */

// Local Variables:
// mode: c++
// End:
