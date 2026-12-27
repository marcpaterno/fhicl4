// ======================================================================
//
// Library entry point for dumping processed configuration files
//
// ======================================================================

#include "tools/fhicl_dump_main.h"

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/detail/print_mode.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/lookup_policy.h"
#include "fhiclcpp4/unit_system.h"
#include "tools/detail/program_options.h"
#include "tools/detail/unit_loader.h"

#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <variant>

using namespace fhicl4;
using namespace fhicl4::detail;

using std::string;

namespace {

  string const fhicl_env_var{"FHICL_FILE_PATH"};

  struct Help {
    std::string msg;
  };

  struct Options {
    print_mode mode{print_mode::raw};
    bool quiet{false};
    string output_filename;
    string input_filename;
    lookup_policy policy;
    string policy_name;
    string lookup_path;
    unit_source_options unit_source;
    std::optional<string> emit_units_file;
  };

  std::variant<Options, Help> process_arguments(int argc,
                                                char const* const* argv);

  void
  write_units_file(std::string const& path, unit_system const& units)
  {
    std::string const text = units.to_declarative_text();
    if (path == "-") {
      std::cout << text;
      if (!std::cout) {
        throw exception{other}
          << "Failed to write declarative units to STDOUT.\n";
      }
      return;
    }
    std::ofstream out{path, std::ios::binary};
    if (!out.is_open()) {
      throw exception{other} << "Failed to open units output file '" << path
                             << "'.\n";
    }
    out << text;
    out.close();
    if (!out) {
      throw exception{other} << "Failed to write declarative units to '" << path
                             << "'.\n";
    }
  }
}

//======================================================================

int
fhicl4::fhicl_dump_main(int argc,
                        char const* const* argv,
                        unit_system const* preloaded_units)
{
  auto opts_or_help = process_arguments(argc, argv);
  if (std::holds_alternative<Help>(opts_or_help)) {
    std::cout << std::get<Help>(opts_or_help).msg;
    return 0;
  }

  auto& opts = std::get<Options>(opts_or_help);
  auto const units =
    loaded_unit_system::resolve(preloaded_units, opts.unit_source);

  if (opts.emit_units_file.has_value() && opts.input_filename.empty()) {
    write_units_file(*opts.emit_units_file, units.system());
    return 0;
  }

  auto const pset = fhicl4::ParameterSet::make(
    opts.input_filename, opts.policy, units.system());

  if (opts.emit_units_file.has_value()) {
    write_units_file(*opts.emit_units_file, units.system());
  }

  if (opts.quiet)
    return 0;

  std::ofstream output;
  if (!opts.output_filename.empty())
    output.open(opts.output_filename);
  std::ostream& os = opts.output_filename.empty() ? std::cout : output;

  char const* const prog =
    (argc > 0 && argv && argv[0]) ? argv[0] : "fhicl-dump";

  os << "# Produced from '" << prog << "' using:\n"
     << "#   Input  : " << opts.input_filename << '\n'
     << "#   Policy : " << opts.policy_name << '\n'
     << "#   Path   : \"" << opts.lookup_path << "\"\n\n"
     << pset.to_indented_string(0, opts.mode);
  return 0;
}

//======================================================================

namespace {

  std::variant<Options, Help>
  process_arguments(int argc, char const* const* argv)
  {
    namespace bpo = boost::program_options;

    Options opts;

    bool annotate{false};
    bool prefix_annotate{false};

    bpo::options_description desc("fhicl-dump [-c] <file>\nOptions");
    // clang-format off
    desc.add_options()
      ("help,h", "produce this help message")
      ("config,c", bpo::value<std::string>(&opts.input_filename), "input file")
      ("output,o", bpo::value<std::string>(&opts.output_filename),
         "output file (default is STDOUT)")
      ("annotate,a",
         bpo::bool_switch(&annotate),
         "include source location annotations")
      ("prefix-annotate",
         bpo::bool_switch(&prefix_annotate),
         "include source location annotations on line preceding parameter "
         "assignment (mutually exclusive with 'annotate' option)")
      ("quiet,q", "suppress output to STDOUT")
      ("lookup-policy,l",
         bpo::value<string>()->default_value("permissive"), "see --supported-policies")
      ("path,p",
         bpo::value<std::string>(&opts.lookup_path)->default_value(fhicl_env_var),
         "path or environment variable to be used by lookup-policy")
      ("supported-policies", "list the supported file lookup policies")
      ("emit-units-file",
         bpo::value<std::string>(),
         "serialize the active unit system to <path> (or '-' for STDOUT)");
    // clang-format on
    add_unit_source_options(desc);

    bpo::positional_options_description p;
    p.add("config", -1);

    auto const vm = parsed_program_options(argc, argv, desc, p);

    if (vm.count("help")) {
      std::ostringstream os;
      os << desc << '\n';
      return Help{os.str()};
    }

    if (vm.count("supported-policies")) {
      return Help{lookup_policy::help_message()};
    }

    opts.unit_source = extract_unit_source_options(vm);
    if (vm.count("emit-units-file")) {
      opts.emit_units_file = vm["emit-units-file"].as<std::string>();
      if (opts.emit_units_file->empty()) {
        throw exception{other}
          << "Output path for '--emit-units-file' must not be empty.\n";
      }
    }

    if (vm.count("quiet")) {
      if (annotate || prefix_annotate) {
        throw exception{other} << "Cannot specify both '--quiet' and "
                                  "'--(prefix-)annotate' options.\n";
      }
      opts.quiet = true;
    }

    if (annotate && prefix_annotate) {
      throw exception{other} << "Cannot specify both '--annotate' and "
                                "'--prefix-annotate' options.\n";
    }

    if (vm.count("lookup-policy") > 0) {
      opts.policy_name = vm["lookup-policy"].as<std::string>();
      opts.policy =
        lookup_policy::from_name(opts.policy_name, opts.lookup_path);
    }

    if (annotate)
      opts.mode = print_mode::annotated;
    if (prefix_annotate)
      opts.mode = print_mode::prefix_annotated;

    if (!vm.count("config") && !opts.emit_units_file.has_value()) {
      std::ostringstream err_stream;
      err_stream << "\nMissing input configuration file.\n\n" << desc << '\n';
      throw exception{other} << err_stream.str();
    }

    if (opts.emit_units_file.has_value() && *opts.emit_units_file == "-" &&
        !opts.input_filename.empty() && !opts.quiet &&
        opts.output_filename.empty()) {
      throw exception{other}
        << "Cannot use '--emit-units-file -' while also dumping configuration "
           "to STDOUT; omit the input file or pass '--output' or '--quiet'.\n";
    }

    return opts;
  }
}
