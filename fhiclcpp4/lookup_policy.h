#ifndef FHICLCPP4_LOOKUP_POLICY_H
#define FHICLCPP4_LOOKUP_POLICY_H

#include <string>
#include <string_view>
#include <vector>

namespace fhicl4 {
  class lookup_policy {
  public:
    enum class mode { none, all, nonabsolute, after1, permissive };

    lookup_policy() = default;
    // For searching modes, paths is an environment variable name or a
    // colon-delimited list. Use a trailing colon for a single literal
    // directory (permissive also accepts one without the colon).
    explicit lookup_policy(mode selection,
                           std::string paths = "FHICL_FILE_PATH");
    static lookup_policy from_name(std::string_view name, std::string paths);
    static std::string help_message();

    std::string operator()(std::string const& filename);
    // Restart first-file handling before reusing a policy for another document.
    void
    reset() noexcept
    {
      first_ = true;
    }

  private:
    mode mode_{mode::none};
    std::vector<std::string> directories_{};
    bool first_{true};
  };
}

#endif // FHICLCPP4_LOOKUP_POLICY_H
