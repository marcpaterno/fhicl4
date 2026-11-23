// ======================================================================
//
// fhicl-expand: read/write specified text, replacing each #include
//               directive with the corresponding file's contents
//
//  If called with no arguments, fhicl-expand reads from standard in.
//  If called with one or more arguments, each argument is
//  interepreted as the name of a file to be processed. If '-' (a
//  single hyphen) is passed as a filename, this is interpreted as
//  instruction to read from standard input.
//
//  By default, the expanded inputs are all written to standard
//  output, and any errors during processing are written to standard
//  error. The -o (or --output) and -e (or --error) options can be
//  used to send output to the named files.
//  ======================================================================

#include "fhiclcpp4/detail/document_source.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/lookup_policy.h"
#include "tools/detail/program_options.h"

#include <fstream>
#include <iostream>
#include <string>
#include <variant>
#include <vector>

namespace {

  std::string const fhicl_env_var{"FHICL_FILE_PATH"};

  using std::string;
  using strings = std::vector<string>;

  struct Help {};

  struct Options {
    string error_filename;
    string output_filename;
    strings input_filenames;
    fhicl4::lookup_policy policy;
    string lookup_path;
  };

  std::variant<Options, Help> process_arguments(int argc, char** argv);

  int do_including(std::string const& starting_filename,
                   fhicl4::lookup_policy& lookup_policy,
                   std::ostream& to,
                   std::ostream& err);
}

// ===================================================================

int
main(int argc, char** argv)
{
  std::variant<Options, Help> result;
  try {
    result = process_arguments(argc, argv);
  }
  catch (fhicl4::exception const& e) {
    std::cerr << e.what();
    return 1;
  }
  if (std::holds_alternative<Help>(result))
    return 0;
  auto& opts = std::get<Options>(result);

  // Set output/error streams
  std::ofstream output;
  std::ofstream errors;
  if (!opts.output_filename.empty())
    output.open(opts.output_filename);
  if (!opts.error_filename.empty())
    errors.open(opts.error_filename);
  std::ostream& out = opts.output_filename.empty() ? std::cout : output;
  std::ostream& err = opts.error_filename.empty() ? std::cerr : errors;

  int nfailures{};
  for (std::string const& filename : opts.input_filenames)
    nfailures += do_including(filename, opts.policy, out, err);

  return nfailures;
}

// ===================================================================

namespace {

  std::variant<Options, Help>
  process_arguments(int argc, char** argv)
  {
    using namespace std;
    namespace bpo = boost::program_options;

    // Parse the command line:

    bpo::options_description desc("fhicl-expand <options> [files]\nOptions");
    Options opts;
    // clang-format off
    desc.add_options()
      ("help,h", "produce help message")
      ("inputs,i", bpo::value<strings>(&opts.input_filenames), "input files")
      ("output,o", bpo::value<string>(&opts.output_filename), "output file")
      ("error,e", bpo::value<string>(&opts.error_filename), "error file")
      ("lookup-policy,l",
         bpo::value<string>()->default_value("permissive"), "see --supported-policies")
      ("path,p",
         bpo::value<string>(&opts.lookup_path)->default_value(fhicl_env_var),
        "path or environment variable to be used by lookup-policy")
      ("supported-policies", "list the supported file lookup policies");
    // clang-format on

    bpo::positional_options_description pd;
    pd.add("inputs", -1);

    auto const vm =
      fhicl4::detail::parsed_program_options(argc, argv, desc, pd);

    // Interpret options:

    if (vm.count("help")) {
      std::cout << desc << "\n";
      return Help{};
    }

    if (vm.count("supported-policies")) {
      std::cout << fhicl4::lookup_policy::help_message();
      return Help{};
    }

    if (vm.count("lookup-policy") > 0) {
      opts.policy = fhicl4::lookup_policy::from_name(
        vm["lookup-policy"].as<std::string>(), opts.lookup_path);
    }

    if (opts.input_filenames.empty())
      opts.input_filenames.push_back("-");

    return opts;
  }

  int
  do_including(std::string const& starting_filename,
               fhicl4::lookup_policy& lookup_policy,
               std::ostream& to,
               std::ostream& err)
  try {
    fhicl4::detail::document_source inc{starting_filename, lookup_policy};
    to << inc.text();
    return 0;
  }
  catch (fhicl4::exception const& e) {
    err << "Error for file: " << starting_filename << '\n' << e.what() << '\n';
    return 1;
  }
}
