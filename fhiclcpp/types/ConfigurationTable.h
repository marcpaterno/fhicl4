#ifndef fhiclcpp_types_ConfigurationTable_h
#define fhiclcpp_types_ConfigurationTable_h

#include "fhiclcpp/types/Table.h"

namespace fhicl {

  class ParameterSet;
  namespace detail {
    class ParameterBase;
  }

  class ConfigurationTable {
  public:
    virtual ~ConfigurationTable() = default;

    // The returned pointer borrows from this table.
    fhicl::detail::ParameterBase const*
    parameter_base() const
    {
      return get_parameter_base();
    }

  private:
    virtual fhicl::detail::ParameterBase const* get_parameter_base() const = 0;
  };

  template <typename T, keys_to_ignore_provider... KeysToIgnore>
  class WrappedTable : public ConfigurationTable {
  public:
    WrappedTable(fhicl::Name&& name) : table_{std::move(name)} {}
    WrappedTable(fhicl::ParameterSet const& pset) : table_{pset} {}
    auto const&
    operator()() const
    {
      return table_();
    }
    auto const&
    get_PSet() const
    {
      return table_.get_PSet();
    }

  private:
    fhicl::Table<T, KeysToIgnore...> table_;
    fhicl::detail::ParameterBase const*
    get_parameter_base() const override
    {
      return &table_;
    }
  };
}

// Local variables:
// mode: c++
// End:
#endif /* fhiclcpp_types_ConfigurationTable_h */
