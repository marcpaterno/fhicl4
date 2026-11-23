#include "fhiclcpp4/detail/demangle.h"

#if __has_include(<cxxabi.h>)
#include <cstdlib>
#include <cxxabi.h>
#include <memory>
#endif

std::string
fhicl4::detail::demangle_symbol(char const* name)
{
#if __has_include(<cxxabi.h>)
  std::unique_ptr<char, decltype(&std::free)> const demangled{
    abi::__cxa_demangle(name, nullptr, nullptr, nullptr), &std::free};
  if (demangled)
    return demangled.get();
#endif
  return name;
}
