#ifndef tools_detail_unit_loader_h
#define tools_detail_unit_loader_h

#include "fhiclcpp4/unit_system.h"

#include <boost/program_options.hpp>

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace fhicl4::detail {

  struct unit_source_options {
    std::optional<std::string> units_plugin;
    std::optional<std::string> units_file;
  };

  void add_unit_source_options(
    boost::program_options::options_description& desc);

  unit_source_options extract_unit_source_options(
    boost::program_options::variables_map const& vm);

  class loaded_unit_system {
  public:
    loaded_unit_system() = default;
    ~loaded_unit_system();

    loaded_unit_system(loaded_unit_system&& other) noexcept;
    loaded_unit_system& operator=(loaded_unit_system&& other) noexcept;
    loaded_unit_system(loaded_unit_system const&) = delete;
    loaded_unit_system& operator=(loaded_unit_system const&) = delete;

    static loaded_unit_system resolve(unit_system const* preloaded_units,
                                      unit_source_options const& source);

    unit_system const& system() const noexcept;

  private:
    unit_system const* active_{nullptr};
    std::unique_ptr<unit_system> owned_;
    void* dl_handle_{nullptr};
  };

  unit_def evaluate_unit_expression(std::string_view expr,
                                    unit_system const& units);

} // namespace fhicl4::detail

#endif /* tools_detail_unit_loader_h */

// Local Variables:
// mode: c++
// End:
