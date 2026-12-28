#ifndef TOOLS_DETAIL_PROGRAM_OPTIONS_H
#define TOOLS_DETAIL_PROGRAM_OPTIONS_H

#include "fhiclcpp4/exception.h"

#include <boost/program_options.hpp>

namespace fhicl4::detail {
  inline boost::program_options::variables_map
  parsed_program_options(
    int argc,
    char const* const* argv,
    boost::program_options::options_description const& description,
    boost::program_options::positional_options_description const& positional)
  try {
    namespace bpo = boost::program_options;
    bpo::variables_map result;
    bpo::store(bpo::command_line_parser(argc, argv)
                 .options(description)
                 .style(bpo::command_line_style::default_style &
                        ~bpo::command_line_style::allow_guessing)
                 .positional(positional)
                 .run(),
               result);
    bpo::notify(result);
    return result;
  }
  catch (boost::program_options::error const& error) {
    char const* const prog = (argc > 0 && argv && argv[0]) ? argv[0] : "fhicl";
    throw fhicl4::exception{fhicl4::other}
      << "Error processing command line in " << prog << ": " << error.what()
      << '\n';
  }
}

#endif // TOOLS_DETAIL_PROGRAM_OPTIONS_H
