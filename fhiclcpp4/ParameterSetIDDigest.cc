// ParameterSetID digest generation, kept separate for collision tests.

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/ParameterSetID.h"

#include <xxhash.h>

#include <algorithm>
#include <iterator>

#if XXH_VERSION_NUMBER < 800
#error "fhicl4 requires xxHash 0.8.0 or newer"
#endif

void
fhicl4::ParameterSetID::reset(ParameterSet const& ps)
{
  auto const canonical = ps.to_string();
  XXH128_canonical_t digest;
  XXH128_canonicalFromHash(&digest,
                           XXH3_128bits(canonical.data(), canonical.size()));
  std::copy(std::begin(digest.digest), std::end(digest.digest), id_.begin());
  valid_ = true;
}
