#include "fhiclcpp4/parse_shims_opts.h"
#include "fhiclcpp4/stdmap_shims.h"

#include <string>

int
main()
{
  shims::map<std::string, double> m;
  m.emplace("twopointfive", 2.5);
  auto iir = m.find("twopointfive");
  auto iil = m.find("twopointfive");
  bool b = m == m;
}
