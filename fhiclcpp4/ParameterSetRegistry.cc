#include "fhiclcpp4/ParameterSetRegistry.h"

std::recursive_mutex fhicl4::ParameterSetRegistry::mutex_{};
