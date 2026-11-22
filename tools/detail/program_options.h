#ifndef tools_detail_program_options_h
#define tools_detail_program_options_h

#include "fhiclcpp/exception.h"

#include <boost/program_options.hpp>

namespace fhicl::detail {
  inline boost::program_options::variables_map
  parsed_program_options(
    int argc,
    char** argv,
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
    throw fhicl::exception{fhicl::other} << "Error processing command line in "
                                         << argv[0] << ": " << error.what()
                                         << '\n';
  }
}

#endif
