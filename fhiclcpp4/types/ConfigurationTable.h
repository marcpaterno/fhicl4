#ifndef FHICLCPP4_TYPES_CONFIGURATIONTABLE_H
#define FHICLCPP4_TYPES_CONFIGURATIONTABLE_H

#include "fhiclcpp4/types/Table.h"

namespace fhicl4 {

  class ParameterSet;
  namespace detail {
    class ParameterBase;
  }

  class ConfigurationTable {
  public:
    virtual ~ConfigurationTable() = default;

    // The returned pointer borrows from this table.
    fhicl4::detail::ParameterBase const*
    parameter_base() const
    {
      return get_parameter_base();
    }

  private:
    virtual fhicl4::detail::ParameterBase const* get_parameter_base() const = 0;
  };

  template <typename T, keys_to_ignore_provider... KeysToIgnore>
  class WrappedTable : public ConfigurationTable {
  public:
    WrappedTable(fhicl4::Name&& name) : table_{std::move(name)} {}
    WrappedTable(fhicl4::ParameterSet const& pset) : table_{pset} {}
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
    fhicl4::Table<T, KeysToIgnore...> table_;
    fhicl4::detail::ParameterBase const*
    get_parameter_base() const override
    {
      return &table_;
    }
  };
}

// Local variables:
// mode: c++
// End:
#endif // FHICLCPP4_TYPES_CONFIGURATIONTABLE_H
