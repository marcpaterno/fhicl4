#ifndef fhiclcpp4_ParameterSet_h
#define fhiclcpp4_ParameterSet_h

// ======================================================================
//
// ParameterSet
//
// ======================================================================

#include "fhiclcpp4/ParameterSetID.h"
#include "fhiclcpp4/coding.h"
#include "fhiclcpp4/detail/ParameterSetImplHelpers.h"
#include "fhiclcpp4/detail/demangle.h"
#include "fhiclcpp4/detail/encode_extended_value.h"
#include "fhiclcpp4/detail/print_mode.h"
#include "fhiclcpp4/detail/try_blocks.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/fwd.h"
#include "fhiclcpp4/lookup_policy.h"

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <typeinfo>
#include <unordered_map>
#include <vector>

// ----------------------------------------------------------------------

class fhicl4::ParameterSet {
public:
  using ps_atom_t = fhicl4::detail::ps_atom_t;
  using ps_sequence_t = fhicl4::detail::ps_sequence_t;
  using annot_t = std::unordered_map<std::string, std::string>;

  // compiler generates default c'tor, d'tor, copy c'tor, copy assignment

  static ParameterSet make(intermediate_table const& tbl);
  static ParameterSet make(extended_value const& xval);
  static ParameterSet make(std::string const& str);
  static ParameterSet make(std::string const& filename,
                            lookup_policy& policy);

  // observers:
  bool is_empty() const;
  ParameterSetID id() const;

  std::string to_string() const;
  std::string to_compact_string() const;

  std::string to_indented_string() const;
  std::string to_indented_string(unsigned initial_indent_level) const;
  std::string to_indented_string(unsigned initial_indent_level,
                                 bool annotate) const;
  std::string to_indented_string(unsigned initial_indent_level,
                                 detail::print_mode pm) const;

  std::vector<std::string> get_names() const;
  std::vector<std::string> get_pset_names() const;
  std::vector<std::string> get_all_keys() const;

  // retrievers (nested key OK):
  bool has_key(std::string const& key) const;
  bool is_key_to_table(std::string const& key) const;
  bool is_key_to_sequence(std::string const& key) const;
  bool is_key_to_atom(std::string const& key) const;

  template <class T>
  std::optional<T> get_if_present(std::string const& key) const;
  template <class T, class Via>
  std::optional<T> get_if_present(std::string const& key,
                                  T convert(Via const&)) const;

  // Obsolete interface
  template <class T>
  bool get_if_present(std::string const& key, T& value) const;
  template <class T, class Via>
  bool get_if_present(std::string const& key,
                      T& value,
                      T convert(Via const&)) const;

  template <class T>
  T get(std::string const& key) const;
  template <class T, class Via>
  T get(std::string const& key, T convert(Via const&)) const;
  template <class T>
  T get(std::string const& key, T const& default_value) const;
  template <class T, class Via>
  T get(std::string const& key,
        T const& default_value,
        T convert(Via const&)) const;

  std::string get_src_info(std::string const& key) const;

  // Facility to traverse the ParameterSet tree
  void walk(ParameterSetWalker& psw) const;

  // inserters (key must be local: no nesting):
  void put(std::string const& key); // Implicit nil value.
  template <class T>                // Fail on preexisting key.
  void put(std::string const& key, T const& value);
  void put_or_replace(std::string const& key); // Implicit nil value.
  template <class T>                           // Succeed.
  void put_or_replace(std::string const& key, T const& value);
  template <class T> // Fail if preexisting key of incompatible type.
  void put_or_replace_compatible(std::string const& key, T const& value);

  // deleters:
  bool erase(std::string const& key);

  // comparators:
  bool operator==(ParameterSet const& other) const;
  bool operator!=(ParameterSet const& other) const;

private:
  using map_t = std::map<std::string, std::any>;
  using map_iter_t = map_t::const_iterator;

  map_t mapping_;
  annot_t srcMapping_;
  mutable ParameterSetID id_;

  // Private inserters.
  void insert_(std::string const& key, std::any const& value);
  void insert_or_replace_(std::string const& key, std::any const& value);
  void insert_or_replace_compatible_(std::string const& key,
                                     std::any const& value);

  std::string to_string_(bool compact = false) const;
  std::string stringify_(std::any const& a, bool compact = false) const;

  bool key_is_type_(std::string const& key,
                    std::function<bool(std::any const&)> func) const;

  // Local retrieval only.
  template <class T>
  std::optional<T> get_one_(std::string const& key) const;
  bool find_one_(std::string const& key) const;
  std::optional<ParameterSet> descend_(
    std::vector<std::string> const& names) const;

}; // ParameterSet

// ======================================================================
// Explicit instantiations for commonly used types

#define _DECODE_ATOM_(T) void fhicl4::detail::decode<T>(std::any const&, T&)

#define _DECODE_SEQUENCE_(T)                                                   \
  void fhicl4::detail::decode<T::value_type>(std::any const&, T&)

#define _GET_ONE_(T)                                                           \
  std::optional<T> fhicl4::ParameterSet::get_one_<T>(std::string const&) const

#define _GET(T) T fhicl4::ParameterSet::get<T>(std::string const&) const

#define _GET_WITH_DEFAULT(T)                                                   \
  T fhicl4::ParameterSet::get<T>(std::string const&, T const&) const

#define _GET_IF_PRESENT(T)                                                     \
  std::optional<T> fhicl4::ParameterSet::get_if_present<T>(std::string const&) \
    const

#define _EXTERN_INSTANTIATE_GET(FHICL_TYPE, T)                                 \
  extern template _DECODE_##FHICL_TYPE##_(T);                                  \
  extern template _GET_ONE_(T);                                                \
  extern template _GET(T);                                                     \
  extern template _GET_WITH_DEFAULT(T);                                        \
  extern template _GET_IF_PRESENT(T)

_EXTERN_INSTANTIATE_GET(ATOM, bool);
_EXTERN_INSTANTIATE_GET(ATOM, int);
_EXTERN_INSTANTIATE_GET(ATOM, unsigned);
_EXTERN_INSTANTIATE_GET(ATOM, float);
_EXTERN_INSTANTIATE_GET(ATOM, double);
_EXTERN_INSTANTIATE_GET(ATOM, std::string);
_EXTERN_INSTANTIATE_GET(ATOM, fhicl4::ParameterSet);

// Instantiate std::vector of same types except 'bool'.
_EXTERN_INSTANTIATE_GET(SEQUENCE, std::vector<int>);
_EXTERN_INSTANTIATE_GET(SEQUENCE, std::vector<unsigned>);
_EXTERN_INSTANTIATE_GET(SEQUENCE, std::vector<float>);
_EXTERN_INSTANTIATE_GET(SEQUENCE, std::vector<double>);
_EXTERN_INSTANTIATE_GET(SEQUENCE, std::vector<std::string>);
_EXTERN_INSTANTIATE_GET(SEQUENCE, std::vector<fhicl4::ParameterSet>);

// ======================================================================

inline std::string
fhicl4::ParameterSet::to_string() const
{
  return to_string_();
}

inline std::string
fhicl4::ParameterSet::to_compact_string() const
{
  return to_string_(true);
}

inline bool
fhicl4::ParameterSet::is_key_to_table(std::string const& key) const
{
  return key_is_type_(key, &detail::is_table);
}

inline bool
fhicl4::ParameterSet::is_key_to_sequence(std::string const& key) const
{
  return key_is_type_(key, &detail::is_sequence);
}

inline bool
fhicl4::ParameterSet::is_key_to_atom(std::string const& key) const
{
  return key_is_type_(key, [](std::any const& a) {
    return !(detail::is_sequence(a) || detail::is_table(a));
  });
}

template <class T>
void
fhicl4::ParameterSet::put(std::string const& key, T const& value)
{
  auto insert = [this, &value](auto const& key) {
    using detail::encode;
    this->insert_(key, std::any(encode(value)));
  };
  detail::try_insert(insert, key);
}

template <class T>
void
fhicl4::ParameterSet::put_or_replace(std::string const& key, T const& value)
{
  auto insert_or_replace = [this, &value](auto const& key) {
    using detail::encode;
    this->insert_or_replace_(key, std::any(encode(value)));
    srcMapping_.erase(key);
  };
  detail::try_insert(insert_or_replace, key);
}

template <class T>
void
fhicl4::ParameterSet::put_or_replace_compatible(std::string const& key,
                                                T const& value)
{
  auto insert_or_replace_compatible = [this, &value](auto const& key) {
    using detail::encode;
    this->insert_or_replace_compatible_(key, std::any(encode(value)));
    srcMapping_.erase(key);
  };
  detail::try_insert(insert_or_replace_compatible, key);
}

// ----------------------------------------------------------------------

template <class T>
std::optional<T>
fhicl4::ParameterSet::get_if_present(std::string const& key) const
{
  auto keys = detail::get_names(key);
  if (auto ps = descend_(keys.tables())) {
    return ps->get_one_<T>(keys.last());
  }
  return std::nullopt;
}

template <class T, class Via>
std::optional<T>
fhicl4::ParameterSet::get_if_present(std::string const& key,
                                     T convert(Via const&)) const
{
  auto go_between = get_if_present<Via>(key);
  if (not go_between) {
    return std::nullopt;
  }
  return std::make_optional(convert(*go_between));
} // get_if_present<>()

template <class T>
bool
fhicl4::ParameterSet::get_if_present(std::string const& key, T& value) const
{
  if (auto present_parameter = get_if_present<T>(key)) {
    value = *present_parameter;
    return true;
  }
  return false;
}

template <class T, class Via>
bool
fhicl4::ParameterSet::get_if_present(std::string const& key,
                                     T& result,
                                     T convert(Via const&)) const
{
  if (auto present_parameter = get_if_present<T>(key, convert)) {
    result = *present_parameter;
    return true;
  }
  return false;
} // get_if_present<>()

template <class T>
T
fhicl4::ParameterSet::get(std::string const& key) const
{
  auto result = get_if_present<T>(key);
  return result ? *result : throw fhicl4::exception(cant_find, key);
}

template <class T, class Via>
T
fhicl4::ParameterSet::get(std::string const& key, T convert(Via const&)) const
{
  auto result = get_if_present<T>(key, convert);
  return result ? *result : throw fhicl4::exception(cant_find, key);
}

template <class T>
T
fhicl4::ParameterSet::get(std::string const& key, T const& default_value) const
{
  auto result = get_if_present<T>(key);
  return result ? *result : default_value;
}

template <class T, class Via>
T
fhicl4::ParameterSet::get(std::string const& key,
                          T const& default_value,
                          T convert(Via const&)) const
{
  auto result = get_if_present<T>(key, convert);
  return result ? *result : default_value;
}

// ----------------------------------------------------------------------

inline bool
fhicl4::ParameterSet::operator==(ParameterSet const& other) const
{
  return id() == other.id();
}

inline bool
fhicl4::ParameterSet::operator!=(ParameterSet const& other) const
{
  return !operator==(other);
}

// ----------------------------------------------------------------------

namespace fhicl4::detail {
  template <typename T>
  std::string
  parameter_type_label()
  {
    if constexpr (has_value_codec<T>) {
      return std::string{value_codec<T>::type_name()};
    } else {
      return demangle_symbol(typeid(T).name());
    }
  }
}

template <class T>
std::optional<T>
fhicl4::ParameterSet::get_one_(std::string const& key) const
{
  T value;
  try {
    auto skey = detail::get_sequence_indices(key);

    map_iter_t it = mapping_.find(skey.name());
    if (it == mapping_.end()) {
      return std::nullopt;
    }

    auto a = it->second;
    if (!detail::find_an_any(
          skey.indices().cbegin(), skey.indices().cend(), a)) {
      throw fhicl4::exception(error::cant_find);
    }

    using detail::decode;
    decode(a, value);
    return std::make_optional(value);
  }
  catch (fhicl4::exception const& e) {
    std::ostringstream errmsg;
    errmsg << "\nUnsuccessful attempt to convert FHiCL parameter '" << key
           << "' to type '" << detail::parameter_type_label<T>() << "'.\n\n"
           << "[Specific error:]";
    throw fhicl4::exception(type_mismatch, errmsg.str(), e);
  }
  catch (std::exception const& e) {
    std::ostringstream errmsg;
    errmsg << "\nUnsuccessful attempt to convert FHiCL parameter '" << key
           << "' to type '" << detail::parameter_type_label<T>() << "'.\n\n"
           << "[Specific error:]\n"
           << e.what() << "\n\n";
    throw fhicl4::exception(type_mismatch, errmsg.str());
  }
}

// ----------------------------------------------------------------------

namespace fhicl4 {
  template <>
  void ParameterSet::put(std::string const& key,
                         fhicl4::extended_value const& value);
}

// ======================================================================

#endif /* fhiclcpp4_ParameterSet_h */

// Local Variables:
// mode: c++
// End:
