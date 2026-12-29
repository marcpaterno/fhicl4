#include "fhicl4/ParameterSet.h"
#include "fhicl4/ParameterSetRegistry.h"
#include "fhicl4/types/Atom.h"
#include "fhicl4/types/ConfigurationTable.h"
#include "fhicl4/types/detail/SearchAllowedConfiguration.h"
#include "tools/fhicl_get_impl.h"

#ifdef WITH_UNITS
#include "fhicl4/mp_units/Quantity.h"
#include <mp-units/systems/si/unit_symbols.h>
#endif

struct Config {
  fhicl4::Atom<int> value{fhicl4::Name{"value"}};
};

int
main()
{
#ifdef WITH_UNITS
  using mp_units::si::unit_symbols::mm;
  constexpr fhicl4::Quantity<mm> length = 2.0 * mm;
  static_assert(length.numerical_value_in(mm) == 2.0);
#endif
  auto const pset = fhicl4::ParameterSet::make("value: 42");
  fhicl4::WrappedTable<Config> const table{pset};
  auto const& id = fhicl4::ParameterSetRegistry::put(pset);
  fhicl4::ConfigurationTable const& configuration = table;
  auto const* schema = configuration.parameter_base();
  if (pset.get<int>("value") != 42 || table().value() != 42 ||
      !fhicl4::ParameterSetRegistry::has(id) || !schema ||
      !fhicl4::detail::SearchAllowedConfiguration::supports_key(*schema,
                                                                "value")) {
    return 1;
  }
  char program[] = "fhicl-get";
  char help[] = "--help";
  char* args[] = {program, help, nullptr};
  return fhicl4::detail::fhicl_get_impl(2, args);
}
