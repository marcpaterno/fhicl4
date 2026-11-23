#include "fhiclcpp4/types/detail/ValidateThenSet.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/types/detail/ParameterBase.h"
#include "fhiclcpp4/types/detail/PrintAllowedConfiguration.h"
#include "fhiclcpp4/types/detail/SequenceBase.h"
#include "fhiclcpp4/types/detail/optional_parameter_message.h"
#include "fhiclcpp4/types/detail/strip_containing_names.h"
#include "fhiclcpp4/types/detail/validationException.h"

#include <algorithm>
#include <iomanip>
#include <regex>

//====================================================================

fhicl4::detail::ValidateThenSet::ValidateThenSet(
  ParameterSet const& pset,
  std::set<std::string> const& keysToIgnore)
  : pset_{pset}
  , ignorableKeys_{keysToIgnore}
  , userKeys_{pset.get_all_keys()}
  , missingParameters_{}
{
  std::ranges::sort(userKeys_);
}

fhicl4::detail::ValidateThenSet::~ValidateThenSet() = default;

void
fhicl4::detail::ValidateThenSet::enter_table(TableBase&)
{}

void
fhicl4::detail::ValidateThenSet::atom(AtomBase&)
{}

bool
fhicl4::detail::ValidateThenSet::before_action(ParameterBase& p)
{
  // 'ConfigPredicate' condition must be satisfied to continue.
  if (!p.should_use())
    return false;

  // Check that key exists; allow defaulted or optional keys to be
  // absent.
  std::string const& k = strip_first_containing_name(p.key());
  if (!pset_.has_key(k) and !ignorableKeys_.contains(k)) {
    if (!p.has_default() and !p.is_optional()) {
      missingParameters_.emplace_back(&p);
    }
    return false;
  }

  // Sometimes we are able to short-circuit walking the parameters
  // that belong to a sequence.  This is especially helpful for
  // sequences with many entries of atomic type.
  if (is_sequence(p.parameter_type()) and p.preset_value(pset_)) {
    // Remove all entries that match the sequence key and any elements
    // of that sequence.
    auto erase_from =
      std::remove_if(userKeys_.begin(), userKeys_.end(), [&k](auto const& e) {
        return e.find(k + '[') == 0ull or e == k;
      });
    userKeys_.erase(erase_from, userKeys_.cend());
    return false;
  }

  auto erase_from = std::remove(userKeys_.begin(), userKeys_.end(), k);
  userKeys_.erase(erase_from, userKeys_.cend());
  return true;
}

void
fhicl4::detail::ValidateThenSet::after_action(ParameterBase& p)
{
  p.set_value(pset_);
}

//====================================================================

void
fhicl4::detail::ValidateThenSet::enter_sequence(SequenceBase& s)
{
  // Ensure that the supplied parameter represents a sequence.
  auto const& key = strip_first_containing_name(s.key());
  if (!pset_.is_key_to_sequence(key)) {
    throw fhicl4::exception(type_mismatch, "error converting to sequence:\n")
      << "The supplied value of the parameter:\n"
      << "    " << s.key() << '\n'
      << "does not represent a sequence.\n";
  }

  std::regex const r{fhicl4::Name::regex_safe(key) + "\\[\\d+\\]"};
  std::size_t const nElems =
    std::count_if(userKeys_.begin(), userKeys_.end(), [&r](auto const& k) {
      return std::regex_match(k, r);
    });
  s.prepare_elements_for_validation(nElems);
}

//====================================================================

void
fhicl4::detail::ValidateThenSet::delegated_parameter(DelegateBase& dp)
{
  // A delegated parameter must itself be present, but any nested
  // parameters do not need to be present since the nested parameters
  // are potentially validated elsewhere.
  auto const& name = dp.name();
  std::string const pattern{fhicl4::Name::regex_safe(name) + R"((\.|\[))"};
  std::regex const r{pattern};
  auto erase_from =
    std::remove_if(userKeys_.begin(), userKeys_.end(), [&r](auto const& k) {
      return std::regex_search(k, r);
    });
  userKeys_.erase(erase_from, userKeys_.end());
}

//====================================================================

namespace {

  using fhicl4::detail::ParameterBase;
  using fhicl4::detail::PrintAllowedConfiguration;
  using fhicl4::detail::strip_first_containing_name;
  using key_set = std::set<std::string>;

  void
  removeIgnorableKeys(key_set const& ignorable,
                      std::vector<std::string>& extra,
                      std::vector<ParameterBase*>& missing)
  {
    for (auto const& key : ignorable) {

      auto const& subkey = strip_first_containing_name(key);

      // Allow erasure globbing for extra keys (if "parameter" is an
      // ignorable key, then "parameter.a" is also ignorable)
      auto it = std::ranges::find(extra, subkey);
      if (it != extra.cend()) {
        auto match = [&subkey](std::string const& key) {
          return key.find(subkey) == 0ul;
        };
        auto const end = std::find_if_not(it, extra.end(), match);
        extra.erase(it, end);
      }

      // Since all ignorable missing keys are set explicitly, we do
      // not glob erasures.
      auto mit =
        std::remove_if(missing.begin(), missing.end(), [&subkey](auto p) {
          return p->key() == subkey;
        });

      missing.erase(mit, missing.end());
    }
  }

  inline bool
  show_parents(std::string const& k)
  {
    std::size_t const freq =
      std::count(k.begin(), k.end(), '.') + std::count(k.begin(), k.end(), '[');
    return freq > 1;
  }

  std::string
  fillMissingKeysMsg(std::vector<ParameterBase*> const& missingParams)
  {
    if (missingParams.empty())
      return "";

    std::string const prefix{" - " + std::string(3, ' ')};

    std::ostringstream oss;
    oss << "Missing parameters:\n";
    for (auto p : missingParams) {

      // If the key is nested (e.g. pset1.pset2[0] ), show the
      // parents
      PrintAllowedConfiguration pc{oss, show_parents(p->key()), prefix, true};
      pc.walk_over(*p);
    }
    oss << "\n";

    return oss.str();
  }

  std::string
  fillExtraKeysMsg(fhicl4::ParameterSet const& pset,
                   std::vector<std::string> const& extraKeys)
  {
    if (extraKeys.empty())
      return "";

    std::ostringstream oss;
    oss << "Unsupported parameters:\n\n";
    for (auto const& key : extraKeys) {
      oss << " + " << std::setw(30) << std::left << key << " [ "
          << pset.get_src_info(key) << " ]\n";
    }
    oss << '\n';

    return oss.str();
  }
}

void
fhicl4::detail::ValidateThenSet::check_keys()
{
  removeIgnorableKeys(ignorableKeys_, userKeys_, missingParameters_);
  std::string errmsg;
  errmsg += fillMissingKeysMsg(missingParameters_);
  errmsg += fillExtraKeysMsg(pset_, userKeys_);
  if (!errmsg.empty()) {
    std::string fullmsg{detail::optional_parameter_message(false)};
    fullmsg += "\n";
    fullmsg += errmsg;
    throw validationException{fullmsg.c_str()};
  }
}
