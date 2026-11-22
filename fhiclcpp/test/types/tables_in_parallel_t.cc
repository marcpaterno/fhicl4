#include "fhiclcpp/types/Atom.h"
#include "fhiclcpp/types/Table.h"

#include <oneapi/tbb/task_group.h>

namespace {
  struct Config {
    fhicl::Atom<bool> flag{fhicl::Name{"Name"}};
  };
}

int
main()
{
  oneapi::tbb::task_group tasks;
  for (int i = 0; i < 10; ++i) {
    tasks.run([] { fhicl::Table<Config> config{fhicl::Name{"Top"}}; });
  }
  tasks.wait();
}
