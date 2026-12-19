#include "fhiclcpp4/ParameterSetRegistry.h"

std::recursive_mutex fhicl4::ParameterSetRegistry::mutex_{};

auto
fhicl4::ParameterSetRegistry::put_locked_(ParameterSetID const& id,
                                          ParameterSet const& ps)
  -> ParameterSetID const&
{
  auto const [it, inserted] = instance_().registry_.try_emplace(id, ps);
  if (!inserted && it->second.to_string() != ps.to_string()) {
    throw exception{cant_insert} << "Different canonical content for existing "
                                 << "ParameterSetID " << id << '.';
  }
  return it->first;
}
