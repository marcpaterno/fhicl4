#include "tools/fhicl_get_main.h"
#include "tools/fhicl_get_impl.h"

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/lookup_policy.h"
#include "tools/Printer.h"
#include "tools/detail/program_options.h"

#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

namespace {
  std::string const fhicl_env_var{"FHICL_FILE_PATH"};

  struct Help {
    std::string msg;
  };

  struct Options {
    std::string input_filename;
    std::string atom_as{};
    std::string sequence_of{};
    bool names_in{false};
    bool allow_missing{false};
    std::string parameter_key{};
    fhicl4::lookup_policy policy;
    std::string lookup_path;
  };

  using supported_types_t =
    fhicl4::PrinterForTypes<bool, int, double, std::string>;
  using strings_t = std::vector<std::string>;

  std::variant<Options, Help>
  process_arguments(int argc,
                    char const* const* argv,
                    supported_types_t const& supported_types)
  {
    namespace bpo = boost::program_options;

    Options opts;

    bpo::options_description desc(
      "Usage: fhicl-get [options] [key] <file>\n\n"
      "Required parameters:\n"
      "  [key]       A fully-qualified parameter key of the form 'a.b.c.d'.\n"
      "              When used with the --names-in program option, one may "
      "omit\n"
      "              this option to print all top-level names in the file.\n"
      "  <file>      A valid FHiCL document that contains the parameter with\n"
      "              the name as specified for <key>\n\n"
      "Supported options");
    // clang-format off
    desc.add_options()
      ("help,h", "Produce this help message")
      ("atom-as",  bpo::value<std::string>(&opts.atom_as),
       "Return value for the supplied key as an atom with the provided C++ type.")
      ("sequence-of",  bpo::value<std::string>(&opts.sequence_of),
       "Return value for the supplied key as a sequence of the provided C++ type.")
      ("names-in", "Print the top-level names of the supplied key, which "
       "must correspond to a FHiCL table.")
      ("allow-missing",
       "Return to the command line if the supplied key does not exist when using "
       "the --names-in option.")
      ("lookup-policy",
       bpo::value<std::string>()->default_value("permissive"), "see --supported-policies")
      ("lookup-path",
       bpo::value<std::string>(&opts.lookup_path)->default_value(fhicl_env_var),
       "path or environment variable to be used by lookup-policy")
      ("supported-types", "list the C++ types supported for by the --atom-as and --sequence-of options.")
      ("supported-policies", "list the supported file lookup policies");
    // clang-format on

    bpo::options_description positional_desc;
    auto split_args = [&opts](auto const& args) {
      auto const n_args = size(args);
      assert(n_args < 3ull);
      if (n_args == 1ull) {
        opts.input_filename = args[0];
        return;
      }
      if (n_args == 2ull) {
        opts.parameter_key = args[0];
        opts.input_filename = args[1];
      }
    };

    // clang-format off
    positional_desc.add_options()
      ("key-conf", bpo::value<strings_t>()->composing()->notifier(split_args));
    // clang-format on

    bpo::positional_options_description p;
    p.add("key-conf", 2);

    bpo::options_description all;
    all.add(desc).add(positional_desc);

    auto const vm = fhicl4::detail::parsed_program_options(argc, argv, all, p);

    if (vm.count("help")) {
      std::ostringstream oss;
      oss << '\n' << desc << '\n';
      return Help{oss.str()};
    }

    if (vm.count("supported-types")) {
      std::string result{R"(
For the following command line:

  fhicl-get --atom-as=T <key> <file>

the <file> is queried for the <key>, and an attempt is made to
interpret the corresponding value as an object of type T.

If instead the command line were specified as:

  fhicl-get --sequence-of=T <key> <file>

then the value corresponding to <key> would be interpreted as an
std::vector<T> object.

For either the --atom-as or --sequence-of program options, an
exception will be thrown if the <key> parameter does not exist in the
<file>, or if the parameter does not correspond to a value that can be
interpreted according to the user-specified command-line.

)"};
      result += supported_types.help_message();
      result += '\n';
      return Help{result};
    }

    if (vm.count("supported-policies")) {
      return Help{fhicl4::lookup_policy::help_message()};
    }

    if (empty(opts.input_filename)) {
      std::ostringstream err_stream;
      err_stream << "\nMissing input configuration file.\n\n" << desc << '\n';
      throw fhicl4::exception{fhicl4::other} << err_stream.str();
    }

    opts.names_in = vm.count("names-in") == 1;
    auto const options_count = vm.count("atom-as") + vm.count("sequence-of") +
                               static_cast<unsigned>(opts.names_in);

    if (options_count == 0) {
      throw fhicl4::exception{fhicl4::other}
        << "One of the 'atom-as', 'sequence-of', and 'names-in' program "
           "options must be specified.\n";
    }
    if (options_count > 1) {
      throw fhicl4::exception{fhicl4::other}
        << "The 'atom-as', 'sequence-of', and 'names-in' program options "
           "are mutually exclusive and may only appear once in the command "
           "line.\n";
    }

    if (not opts.names_in and empty(opts.parameter_key)) {
      throw fhicl4::exception{fhicl4::other}
        << "A key must be specified unless the '--names-in' option is used.\n";
    }

    opts.allow_missing = vm.count("allow-missing");
    if (opts.allow_missing) {
      if (not opts.names_in) {
        throw fhicl4::exception{fhicl4::other}
          << "The 'allow-missing' program option may be used only with the "
             "'names-in' option.\n";
      }
      if (empty(opts.parameter_key)) {
        throw fhicl4::exception{fhicl4::other}
          << "The 'allow-missing' program option may be used only when a "
             "fully-qualified key is also specified.\n";
      }
    }
    opts.policy = fhicl4::lookup_policy::from_name(
      vm["lookup-policy"].as<std::string>(), opts.lookup_path);
    return opts;
  }

  void
  print_names(fhicl4::ParameterSet const& pset)
  {
    auto const names = pset.get_names();
    for (auto const& name : names) {
      std::cout << name << '\n';
    }
  }

  void
  print_table_names(fhicl4::ParameterSet const& pset,
                    std::string const& key,
                    bool const allow_missing)
  {
    if (empty(key)) {
      // Top-level table
      print_names(pset);
      return;
    }

    if (not pset.has_key(key)) {
      if (allow_missing) {
        return;
      }
      throw fhicl4::exception{fhicl4::other}
        << "A parameter with the fully-qualified key '" << key
        << "' does not exist.";
    }

    if (not pset.is_key_to_table(key)) {
      throw fhicl4::exception{fhicl4::other}
        << "The parameter named '" << key << "' does not have a table value.";
    }

    print_names(pset.get<fhicl4::ParameterSet>(key));
  }
}

int
fhicl4::fhicl_get_main(int argc,
                       char const* const* argv,
                       [[maybe_unused]] unit_system const* preloaded_units)
try {
  supported_types_t const printer_for_types{};
  auto maybe_opts = process_arguments(argc, argv, printer_for_types);

  if (std::holds_alternative<Help>(maybe_opts)) {
    std::cout << std::get<Help>(maybe_opts).msg;
    return 0;
  }

  auto& opts = std::get<Options>(maybe_opts);

  auto const pset =
    fhicl4::ParameterSet::make(opts.input_filename, opts.policy);

  auto const& key = opts.parameter_key;

  if (opts.names_in) {
    print_table_names(pset, key, opts.allow_missing);
    return 0;
  }

  if (not pset.has_key(key)) {
    throw fhicl4::exception{fhicl4::other}
      << "A parameter with the fully-qualified key '" << key
      << "' does not exist.";
  }

  if (not empty(opts.atom_as)) {
    printer_for_types.value_for_atom(pset, opts.atom_as, key);
    return 0;
  }

  if (not empty(opts.sequence_of)) {
    printer_for_types.value_for_sequence(pset, opts.sequence_of, key);
    return 0;
  }

  return 0;
}
catch (std::exception const& e) {
  std::cerr << e.what();
  return 1;
}

int
fhicl4::detail::fhicl_get_impl(int argc, char** argv)
{
  return fhicl4::fhicl_get_main(argc, argv, nullptr);
}
