#ifndef fhiclcpp4_value_codec_h
#define fhiclcpp4_value_codec_h

// ======================================================================
//
// value_codec: Public customization seam for typed values (such as
// physical quantities) stored in ParameterSet and decoded by Typed
// configuration, with libfhiclcpp4-anchored std::any inspection helpers
// safe across -fvisibility=hidden shared-library boundaries (ADR 0005).
//
// ======================================================================

#include "fhiclcpp4/unit_system.h"

#include <any>
#include <concepts>
#include <optional>
#include <string>

namespace fhicl4 {

  template <typename T>
  struct value_codec;

  template <typename T>
  concept has_value_codec = requires(T const& val, std::any const& a, T& out) {
    { value_codec<T>::encode(val) } -> std::same_as<quantity_value>;
    { value_codec<T>::decode(a, out) } -> std::same_as<void>;
    { value_codec<T>::type_name() } -> std::convertible_to<std::string>;
  };

  // libfhiclcpp4-anchored inspection helpers (safe under -fvisibility=hidden).
  bool is_quantity(std::any const& val);
  quantity_value const* as_quantity(std::any const& val);
  bool is_bare_zero(std::any const& val);
  std::optional<double> as_bare_number(std::any const& val);
  std::string describe_value(std::any const& val);

} // namespace fhicl4

#endif /* fhiclcpp4_value_codec_h */

// Local Variables:
// mode: c++
// End:
