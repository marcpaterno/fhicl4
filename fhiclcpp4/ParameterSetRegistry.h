#ifndef fhiclcpp4_ParameterSetRegistry_h
#define fhiclcpp4_ParameterSetRegistry_h

// ======================================================================
//
// ParameterSetRegistry
//
// ======================================================================

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/ParameterSetID.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/fwd.h"

#include <concepts>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace fhicl4 {

  class ParameterSetRegistry;

  namespace detail {
    class HashParameterSetID;

    template <typename FwdIt, typename ValueType>
    concept referent_matches =
      std::same_as<typename std::iterator_traits<FwdIt>::value_type, ValueType>;
  }
}

class fhicl4::detail::HashParameterSetID {
public:
  size_t operator()(ParameterSetID const& id) const;

private:
  std::hash<std::string> hash_;
};

class fhicl4::ParameterSetRegistry {
public:
  ParameterSetRegistry(ParameterSet const&) = delete;
  ParameterSetRegistry(ParameterSet&&) = delete;
  ParameterSetRegistry& operator=(ParameterSet const&) = delete;
  ParameterSetRegistry& operator=(ParameterSet&&) = delete;
  ~ParameterSetRegistry() = default;

  // Type aliases.
  using collection_type = std::
    unordered_map<ParameterSetID, ParameterSet, detail::HashParameterSetID>;
  using key_type = collection_type::key_type;
  using mapped_type = collection_type::mapped_type;
  using value_type = collection_type::value_type;
  using size_type = collection_type::size_type;
  using const_iterator = collection_type::const_iterator;

  // Observers.
  static bool empty();
  static size_type size();

  // Put: an existing ID is accepted only for identical canonical content.
  // 1. A single ParameterSet.
  static ParameterSetID const& put(ParameterSet const& ps);
  // 2. A range of iterator to ParameterSet.
  template <detail::referent_matches<mapped_type> FwdIt>
  static void put(FwdIt begin, FwdIt end);
  // 3. A range of iterator to pair<ParameterSetID, ParameterSet>. For
  // each pair, first == second.id() is a prerequisite.
  template <detail::referent_matches<value_type> FwdIt>
  static void put(FwdIt begin, FwdIt end);
  // 4. A collection_type. For each value_type, first == second.id() is
  // a prerequisite.
  static void put(collection_type const& c);

  // Accessors.
  static collection_type const& get() noexcept;
  static ParameterSet const& get(ParameterSetID const& id);
  static bool get(ParameterSetID const& id, ParameterSet& ps);
  static bool has(ParameterSetID const& id);

private:
  ParameterSetRegistry() = default;
  static ParameterSetRegistry& instance_();
  // Caller holds mutex_; serialization may reenter the registry for tables.
  static ParameterSetID const& put_locked_(ParameterSetID const& id,
                                           ParameterSet const& ps);

  collection_type registry_{};
  static std::recursive_mutex mutex_;
};

inline bool
fhicl4::ParameterSetRegistry::empty()
{
  std::lock_guard sentry{mutex_};
  return instance_().registry_.empty();
}

inline auto
fhicl4::ParameterSetRegistry::size() -> size_type
{
  std::lock_guard sentry{mutex_};
  return instance_().registry_.size();
}

// 1.
inline auto
fhicl4::ParameterSetRegistry::put(ParameterSet const& ps)
  -> ParameterSetID const&
{
  std::lock_guard sentry{mutex_};
  return put_locked_(ps.id(), ps);
}

// 2.
template <fhicl4::detail::referent_matches<
  fhicl4::ParameterSetRegistry::mapped_type> FwdIt>
inline auto
fhicl4::ParameterSetRegistry::put(FwdIt b, FwdIt const e) -> void
{
  // Single insertion acquires the lock for each value.
  for (; b != e; ++b) {
    std::ignore = put(*b);
  }
}

// 3.
template <fhicl4::detail::referent_matches<
  fhicl4::ParameterSetRegistry::value_type> FwdIt>
inline auto
fhicl4::ParameterSetRegistry::put(FwdIt b, FwdIt const e) -> void
{
  std::lock_guard sentry{mutex_};
  for (; b != e; ++b) {
    value_type const& pair = *b;
    auto const& [id, ps] = pair;
    put_locked_(id, ps);
  }
}

// 4.
inline void
fhicl4::ParameterSetRegistry::put(collection_type const& c)
{
  // No lock here -- it will be acquired by 3.
  put(c.cbegin(), c.cend());
}

inline auto
fhicl4::ParameterSetRegistry::get() noexcept -> collection_type const&
{
  std::lock_guard sentry{mutex_};
  return instance_().registry_;
}

inline auto
fhicl4::ParameterSetRegistry::get(ParameterSetID const& id)
  -> ParameterSet const&
{
  std::lock_guard sentry{mutex_};
  auto const& reg = instance_().registry_;
  auto const it = reg.find(id);
  if (it == reg.cend()) {
    throw exception(error::cant_find, "Can't find ParameterSet")
      << "with ID " << id.to_string() << " in the registry.";
  }
  return it->second;
}

inline bool
fhicl4::ParameterSetRegistry::get(ParameterSetID const& id, ParameterSet& ps)
{
  std::lock_guard sentry{mutex_};
  auto const& reg = instance_().registry_;
  auto const it = reg.find(id);
  if (it == reg.cend()) {
    return false;
  }
  ps = it->second;
  return true;
}

inline bool
fhicl4::ParameterSetRegistry::has(ParameterSetID const& id)
{
  std::lock_guard sentry{mutex_};
  auto const& reg = instance_().registry_;
  return reg.find(id) != reg.cend();
}

inline auto
fhicl4::ParameterSetRegistry::instance_() -> ParameterSetRegistry&
{
  static ParameterSetRegistry s_registry;
  return s_registry;
}

inline size_t
fhicl4::detail::HashParameterSetID::operator()(ParameterSetID const& id) const
{
  return hash_(id.to_string());
}

#endif /* fhiclcpp4_ParameterSetRegistry_h */

// Local Variables:
// mode: c++
// End:
