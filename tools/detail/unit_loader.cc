#include "tools/detail/unit_loader.h"

#include "fhiclcpp4/exception.h"

#include <cctype>
#include <charconv>
#include <cstring>
#include <dlfcn.h>
#include <fstream>
#include <iterator>
#include <utility>

namespace {

  using unit_system_getter_t = fhicl4::unit_system const* (*)();

  class unit_expr_parser {
  public:
    unit_expr_parser(std::string_view const expr,
                     fhicl4::unit_system const& units)
      : expr_{expr}, units_{units}
    {}

    fhicl4::unit_def
    parse()
    {
      skip_ws();
      if (pos_ >= expr_.size()) {
        throw fhicl4::exception{fhicl4::other}
          << "Empty unit expression for '--in-unit'.\n";
      }
      auto result = parse_expr();
      skip_ws();
      if (pos_ != expr_.size()) {
        fail("unexpected token '" + std::string{expr_.substr(pos_)} + "'");
      }
      if (result.dim.empty()) {
        throw fhicl4::exception{fhicl4::other}
          << "Target '--in-unit' expression '" << expr_
          << "' is dimensionless; use '--atom-as=double' or "
             "'--sequence-of=double' for dimensionless numbers.\n";
      }
      return result;
    }

  private:
    [[noreturn]] void
    fail(std::string_view const reason) const
    {
      throw fhicl4::exception{fhicl4::other}
        << "Invalid '--in-unit' expression '" << expr_ << "': " << reason
        << ".\n";
    }

    void
    skip_ws()
    {
      while (pos_ < expr_.size() &&
             std::isspace(static_cast<unsigned char>(expr_[pos_]))) {
        ++pos_;
      }
    }

    static bool
    is_ident_start(char const c) noexcept
    {
      auto const uc = static_cast<unsigned char>(c);
      return std::isalpha(uc) != 0 || c == '_';
    }

    static bool
    is_ident_char(char const c) noexcept
    {
      auto const uc = static_cast<unsigned char>(c);
      return std::isalnum(uc) != 0 || c == '_';
    }

    fhicl4::unit_def
    parse_expr()
    {
      auto acc = parse_factor();
      while (true) {
        skip_ws();
        if (pos_ >= expr_.size() ||
            (expr_[pos_] != '*' && expr_[pos_] != '/')) {
          break;
        }
        char const op = expr_[pos_++];
        auto rhs = parse_factor();
        if (op == '*') {
          acc.scale = acc.scale * rhs.scale;
          acc.dim = acc.dim * rhs.dim;
        } else {
          acc.scale = acc.scale / rhs.scale;
          acc.dim = acc.dim / rhs.dim;
        }
      }
      return acc;
    }

    fhicl4::unit_def
    parse_factor()
    {
      auto base = parse_primary();
      skip_ws();
      if (pos_ < expr_.size() && expr_[pos_] == '^') {
        ++pos_;
        skip_ws();
        std::size_t const start = pos_;
        if (pos_ < expr_.size() && (expr_[pos_] == '+' || expr_[pos_] == '-')) {
          ++pos_;
        }
        std::size_t const digits_start = pos_;
        while (pos_ < expr_.size() && expr_[pos_] >= '0' &&
               expr_[pos_] <= '9') {
          ++pos_;
        }
        if (pos_ == digits_start) {
          fail("expected integer exponent after '^'");
        }
        std::string_view token = expr_.substr(start, pos_ - start);
        if (!token.empty() && token.front() == '+') {
          token.remove_prefix(1);
        }
        int exp{};
        auto const [ptr, ec] =
          std::from_chars(token.data(), token.data() + token.size(), exp);
        if (ec != std::errc{} || ptr != token.data() + token.size()) {
          fail("invalid integer exponent '" +
               std::string{expr_.substr(start, pos_ - start)} + "'");
        }
        base.scale = base.scale.pow(exp);
        base.dim = base.dim.pow(exp);
      }
      return base;
    }

    fhicl4::unit_def
    parse_primary()
    {
      skip_ws();
      if (pos_ >= expr_.size()) {
        fail("unexpected end of expression");
      }
      if (expr_[pos_] == '(') {
        ++pos_;
        auto inner = parse_expr();
        skip_ws();
        if (pos_ >= expr_.size() || expr_[pos_] != ')') {
          fail("unclosed '('");
        }
        ++pos_;
        return inner;
      }
      if (expr_[pos_] == '1') {
        if (pos_ + 1 < expr_.size() &&
            (is_ident_char(expr_[pos_ + 1]) || expr_[pos_ + 1] == '.')) {
          fail("unexpected numeric literal");
        }
        ++pos_;
        return fhicl4::unit_def{{1.0, 0}, {}};
      }
      if (is_ident_start(expr_[pos_])) {
        std::size_t const start = pos_;
        ++pos_;
        while (pos_ < expr_.size() && is_ident_char(expr_[pos_])) {
          ++pos_;
        }
        std::string_view const ident = expr_.substr(start, pos_ - start);
        auto const def = units_.lookup(ident);
        if (!def) {
          if (units_.empty()) {
            throw fhicl4::exception{fhicl4::other}
              << "Unknown unit '" << ident << "' in '--in-unit' expression '"
              << expr_
              << "': no unit catalog is active (supply --units-plugin or "
                 "--units-file).\n";
          }
          throw fhicl4::exception{fhicl4::other}
            << "Unknown unit '" << ident << "' in '--in-unit' expression '"
            << expr_ << "'.\n";
        }
        return *def;
      }
      fail("unexpected character '" + std::string(1, expr_[pos_]) + "'");
    }

    std::string_view expr_;
    fhicl4::unit_system const& units_;
    std::size_t pos_{0};
  };

} // namespace

void
fhicl4::detail::add_unit_source_options(
  boost::program_options::options_description& desc)
{
  namespace bpo = boost::program_options;
  // clang-format off
  desc.add_options()
    ("units-plugin",
       bpo::value<std::string>(),
       "shared library exporting extern \"C\" fhicl4::unit_system const* "
       "fhicl_get_unit_system()")
    ("units-file",
       bpo::value<std::string>(),
       "declarative .units file defining the active unit system");
  // clang-format on
}

fhicl4::detail::unit_source_options
fhicl4::detail::extract_unit_source_options(
  boost::program_options::variables_map const& vm)
{
  unit_source_options out;
  if (vm.count("units-plugin")) {
    out.units_plugin = vm["units-plugin"].as<std::string>();
  }
  if (vm.count("units-file")) {
    out.units_file = vm["units-file"].as<std::string>();
  }
  return out;
}

fhicl4::detail::loaded_unit_system::~loaded_unit_system()
{
  if (dl_handle_ != nullptr) {
    dlclose(dl_handle_);
  }
}

fhicl4::detail::loaded_unit_system::loaded_unit_system(
  loaded_unit_system&& other) noexcept
  : active_{std::exchange(other.active_, nullptr)}
  , owned_{std::move(other.owned_)}
  , dl_handle_{std::exchange(other.dl_handle_, nullptr)}
{}

fhicl4::detail::loaded_unit_system&
fhicl4::detail::loaded_unit_system::operator=(
  loaded_unit_system&& other) noexcept
{
  if (this != &other) {
    if (dl_handle_ != nullptr) {
      dlclose(dl_handle_);
    }
    active_ = std::exchange(other.active_, nullptr);
    owned_ = std::move(other.owned_);
    dl_handle_ = std::exchange(other.dl_handle_, nullptr);
  }
  return *this;
}

fhicl4::unit_system const&
fhicl4::detail::loaded_unit_system::system() const noexcept
{
  if (active_ != nullptr) {
    return *active_;
  }
  static unit_system const empty_system;
  return empty_system;
}

fhicl4::detail::loaded_unit_system
fhicl4::detail::loaded_unit_system::resolve(
  unit_system const* const preloaded_units,
  unit_source_options const& source)
{
  if (source.units_plugin.has_value() && source.units_file.has_value()) {
    throw fhicl4::exception{fhicl4::other}
      << "Cannot specify both '--units-plugin' and '--units-file'.\n";
  }

  if (preloaded_units != nullptr) {
    if (source.units_plugin.has_value()) {
      throw fhicl4::exception{fhicl4::other}
        << "Cannot specify '--units-plugin' when a unit system is already "
           "statically preloaded.\n";
    }
    if (source.units_file.has_value()) {
      throw fhicl4::exception{fhicl4::other}
        << "Cannot specify '--units-file' when a unit system is already "
           "statically preloaded.\n";
    }
    loaded_unit_system result;
    result.active_ = preloaded_units;
    return result;
  }

  if (source.units_plugin.has_value()) {
    if (source.units_plugin->empty()) {
      throw fhicl4::exception{fhicl4::other}
        << "Units plugin path for '--units-plugin' must not be empty.\n";
    }
    loaded_unit_system result;
    result.dl_handle_ =
      dlopen(source.units_plugin->c_str(), RTLD_NOW | RTLD_LOCAL);
    if (result.dl_handle_ == nullptr) {
      char const* const err = dlerror();
      throw fhicl4::exception{fhicl4::other}
        << "Failed to load units plugin '" << *source.units_plugin
        << "': " << (err ? err : "unknown dlopen error") << '\n';
    }

    dlerror(); // Clear any prior error state before dlsym.
    void* const sym = dlsym(result.dl_handle_, "fhicl_get_unit_system");
    char const* const sym_err = dlerror();
    if (sym == nullptr || sym_err != nullptr) {
      throw fhicl4::exception{fhicl4::other}
        << "Units plugin '" << *source.units_plugin
        << "' does not export 'fhicl_get_unit_system': "
        << (sym_err ? sym_err : "symbol resolved to null") << '\n';
    }

    unit_system_getter_t getter = nullptr;
    static_assert(sizeof(getter) == sizeof(sym));
    std::memcpy(&getter, &sym, sizeof(getter));

    unit_system const* const sys = getter();
    if (sys == nullptr) {
      throw fhicl4::exception{fhicl4::other}
        << "Units plugin '" << *source.units_plugin
        << "' returned a null unit_system from 'fhicl_get_unit_system()'.\n";
    }
    result.active_ = sys;
    return result;
  }

  if (source.units_file.has_value()) {
    if (source.units_file->empty()) {
      throw fhicl4::exception{fhicl4::other}
        << "Units file path for '--units-file' must not be empty.\n";
    }
    std::ifstream ifs{*source.units_file, std::ios::binary};
    if (!ifs.is_open()) {
      throw fhicl4::exception{fhicl4::other} << "Failed to open units file '"
                                             << *source.units_file << "'.\n";
    }
    std::string const contents{std::istreambuf_iterator<char>{ifs},
                               std::istreambuf_iterator<char>{}};
    if (ifs.bad()) {
      throw fhicl4::exception{fhicl4::other} << "Failed to read units file '"
                                             << *source.units_file << "'.\n";
    }
    loaded_unit_system result;
    try {
      result.owned_ = std::make_unique<unit_system>(
        unit_system::from_declarative_text(contents));
    }
    catch (fhicl4::exception const& e) {
      throw fhicl4::exception{fhicl4::other} << "Failed to load units file '"
                                             << *source.units_file
                                             << "': " << e.what();
    }
    result.active_ = result.owned_.get();
    return result;
  }

  return {};
}

fhicl4::unit_def
fhicl4::detail::evaluate_unit_expression(std::string_view const expr,
                                         unit_system const& units)
{
  return unit_expr_parser{expr, units}.parse();
}
