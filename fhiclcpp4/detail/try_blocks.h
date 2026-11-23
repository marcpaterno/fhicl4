#ifndef fhiclcpp4_detail_try_blocks_h
#define fhiclcpp4_detail_try_blocks_h

#include "fhiclcpp4/exception.h"

#include <string>

namespace fhicl4::detail {
  template <typename L>
  void
  try_insert(L l, std::string const& key)
  try {
    l(key);
  }
  catch (boost::bad_lexical_cast const& e) {
    throw fhicl4::exception{cant_insert, key} << e.what();
  }
  catch (boost::bad_numeric_cast const& e) {
    throw fhicl4::exception{cant_insert, key} << e.what();
  }
  catch (fhicl4::exception const& e) {
    throw fhicl4::exception{cant_insert, key, e};
  }
  catch (std::exception const& e) {
    throw fhicl4::exception{cant_insert, key} << e.what();
  }
}

#endif /* fhiclcpp4_detail_try_blocks_h */

// Local variables:
// mode: c++
// End:
