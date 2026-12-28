#ifndef FHICLCPP4_DETAIL_TRY_BLOCKS_H
#define FHICLCPP4_DETAIL_TRY_BLOCKS_H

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

#endif // FHICLCPP4_DETAIL_TRY_BLOCKS_H

// Local variables:
// mode: c++
// End:
