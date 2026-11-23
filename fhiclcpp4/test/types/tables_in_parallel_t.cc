#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Table.h"

#include <oneapi/tbb/task_group.h>

namespace {
  struct Config {
    fhicl4::Atom<bool> flag{fhicl4::Name{"Name"}};
  };
}

int
main()
{
  oneapi::tbb::task_group tasks;
  for (int i = 0; i < 10; ++i) {
    tasks.run([] { fhicl4::Table<Config> config{fhicl4::Name{"Top"}}; });
  }
  tasks.wait();
}
