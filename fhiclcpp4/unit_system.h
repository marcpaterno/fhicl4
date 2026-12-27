#ifndef fhiclcpp4_unit_system_h
#define fhiclcpp4_unit_system_h

// ======================================================================
//
// unit_system: Explicit physical unit catalog, exact base-10 scaled
// magnitudes, normalized dimension vectors, and two-tier canonical
// formatting.
//
// ======================================================================

#include <compare>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fhicl4 {

  struct dimension_term {
    std::string base_id;
    int exp{};

    auto operator<=>(dimension_term const&) const = default;
  };

  class dimension_vec {
  public:
    dimension_vec() = default;
    explicit dimension_vec(std::vector<dimension_term> terms);

    static dimension_vec base(std::string id, int exp = 1);

    bool
    empty() const noexcept
    {
      return terms_.empty();
    }

    std::vector<dimension_term> const&
    terms() const noexcept
    {
      return terms_;
    }

    auto operator<=>(dimension_vec const&) const = default;

    friend dimension_vec operator*(dimension_vec const& a,
                                   dimension_vec const& b);
    friend dimension_vec operator/(dimension_vec const& a,
                                   dimension_vec const& b);

    dimension_vec pow(int p) const;

  private:
    static std::vector<dimension_term> normalize(
      std::vector<dimension_term> raw);

    std::vector<dimension_term> terms_;
  };

  dimension_vec operator*(dimension_vec const& a, dimension_vec const& b);
  dimension_vec operator/(dimension_vec const& a, dimension_vec const& b);

  struct scaled_number {
    double factor{0.0};
    int exp10{0};

    bool operator==(scaled_number const&) const = default;

    static double pow10(int e);

    double to_double() const;
    scaled_number negate() const;
    scaled_number pow(int p) const;

    friend scaled_number operator*(scaled_number a, scaled_number b);
    friend scaled_number operator/(scaled_number a, scaled_number b);
    friend scaled_number operator+(scaled_number a, scaled_number b);
    friend scaled_number operator-(scaled_number a, scaled_number b);
  };

  scaled_number operator*(scaled_number a, scaled_number b);
  scaled_number operator/(scaled_number a, scaled_number b);
  scaled_number operator+(scaled_number a, scaled_number b);
  scaled_number operator-(scaled_number a, scaled_number b);

  struct unit_def {
    scaled_number scale;
    dimension_vec dim;

    bool operator==(unit_def const&) const = default;
  };

  struct quantity_value {
    scaled_number mag{};
    dimension_vec dim{};
    std::string canonical_text{};

    bool operator==(quantity_value const&) const = default;
  };

  std::string format_canonical_number(double value);

  class unit_system {
  public:
    struct display_unit {
      std::string symbol;
      scaled_number scale_in_root{1.0, 0};

      bool operator==(display_unit const&) const = default;
    };

    using base_display_map = std::map<std::string, display_unit, std::less<>>;
    using preferred_unit_map = std::map<dimension_vec, display_unit>;
    using unit_map = std::map<std::string, unit_def, std::less<>>;

    // Registers a fallback base display unit if base_id is not yet mapped.
    // register_preferred_unit() always takes precedence for single-base dims.
    void register_base_dimension(std::string base_id,
                                 std::string canonical_symbol,
                                 scaled_number scale_in_root = {1.0, 0});

    void register_preferred_unit(std::string display_symbol,
                                 scaled_number scale_in_root,
                                 dimension_vec dim);

    void register_unit(std::string symbol,
                       scaled_number scale,
                       dimension_vec dim);

    bool
    empty() const noexcept
    {
      return base_display_units_.empty() && preferred_units_.empty() &&
             units_.empty();
    }

    std::optional<unit_def> lookup(std::string_view symbol) const;

    base_display_map const&
    base_display_units() const noexcept
    {
      return base_display_units_;
    }

    preferred_unit_map const&
    preferred_units() const noexcept
    {
      return preferred_units_;
    }

    unit_map const&
    units() const noexcept
    {
      return units_;
    }

    std::string format_dimension(dimension_vec const& d) const;
    std::string format_quantity(scaled_number mag,
                                dimension_vec const& d) const;
    quantity_value make_quantity(scaled_number mag, dimension_vec dim) const;

    std::string to_declarative_text() const;
    static unit_system from_declarative_text(std::string_view text);
    void verify_matches(unit_system const& other) const;

  private:
    struct resolved_display {
      std::string symbol;
      scaled_number scale{1.0, 0};
      bool invert_scale{false};
    };

    display_unit display_for_base(std::string const& base_id) const;
    resolved_display resolve_display_(dimension_vec const& d) const;
    static bool is_standard_si_root(std::string_view id) noexcept;

    base_display_map base_display_units_;
    preferred_unit_map preferred_units_;
    unit_map units_;
  };

} // namespace fhicl4

#endif /* fhiclcpp4_unit_system_h */

// Local Variables:
// mode: c++
// End:
