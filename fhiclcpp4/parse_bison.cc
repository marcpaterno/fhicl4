// ======================================================================
//
// parse_bison — Bison/Flex-based FHiCL parser implementation
//
// ======================================================================

#include "fhiclcpp4/parse.h"

#include "fhiclcpp4/FHiCLDriver.h"
#include "fhiclcpp4/detail/document_source.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/extended_value.h"
#include "fhiclcpp4/intermediate_table.h"

// Bison / Flex generated headers
#include "fhicl_parser.tab.h"

#include <cassert>
#include <climits>
#include <cstddef>
#include <sstream>
#include <string>

// Forward declarations for Flex reentrant scanner
extern int fhicl_lex_init(yyscan_t*);
extern int fhicl_lex_destroy(yyscan_t);
typedef struct yy_buffer_state* YY_BUFFER_STATE;
extern YY_BUFFER_STATE fhicl__scan_bytes(const char*, int, yyscan_t);
extern void fhicl__delete_buffer(YY_BUFFER_STATE, yyscan_t);

// ======================================================================

namespace {
  using fhicl4::detail::document_source;

  // Owns a Flex scanner and the buffer it is reading, so that both are
  // released however parsing ends (including by exception).
  class Scanner {
  public:
    explicit Scanner(std::string const& text)
    {
      fhicl_lex_init(&handle_);
      assert(text.size() <= static_cast<std::size_t>(INT_MAX));
      buffer_ =
        fhicl__scan_bytes(text.data(), static_cast<int>(text.size()), handle_);
    }
    ~Scanner()
    {
      fhicl__delete_buffer(buffer_, handle_);
      fhicl_lex_destroy(handle_);
    }
    Scanner(Scanner const&) = delete;
    Scanner& operator=(Scanner const&) = delete;

    yyscan_t
    handle() const noexcept
    {
      return handle_;
    }

  private:
    yyscan_t handle_{};
    YY_BUFFER_STATE buffer_{};
  };

  // Parse a document into the driver or one value into 'single_value'.
  bool
  parse_text(std::string const& text,
             fhicl4::FHiCLDriver& drv,
             fhicl4::bison::detail::value_parse* single_value = nullptr)
  {
    Scanner scanner{text};
    fhicl4::bison::detail::lookahead_filter filter;
    fhicl4::bison::Parser parser{scanner.handle(), drv, single_value, filter};
    try {
      return parser.parse() == 0 && !drv.parse_failed;
    }
    catch (fhicl4::FHiCLDriver::parse_abort const&) {
      return false;
    }
  }

  fhicl4::intermediate_table
  parse_document_source(document_source const& source,
                        fhicl4::unit_system const& units)
  {
    fhicl4::FHiCLDriver drv;
    drv.source = &source;
    drv.units = &units;

    if (!parse_text(source.text(), drv)) {
      throw fhicl4::exception(fhicl4::error::parse_error)
        << "FHiCL parse error:\n"
        << drv.error_message << "\n";
    }

    return std::move(drv.tbl);
  }
} // anonymous namespace

// ======================================================================

fhicl4::intermediate_table
fhicl4::parse_document(std::string const& filename, lookup_policy& policy)
{
  return parse_document(filename, policy, FHiCLDriver::empty_units());
}

fhicl4::intermediate_table
fhicl4::parse_document(std::string const& filename,
                       lookup_policy& policy,
                       unit_system const& units)
{
  return parse_document_source(document_source{filename, policy}, units);
}

fhicl4::intermediate_table
fhicl4::parse_document(std::istream& is, lookup_policy& policy)
{
  return parse_document(is, policy, FHiCLDriver::empty_units());
}

fhicl4::intermediate_table
fhicl4::parse_document(std::istream& is,
                       lookup_policy& policy,
                       unit_system const& units)
{
  return parse_document_source(document_source{is, policy}, units);
}

fhicl4::intermediate_table
fhicl4::parse_document(std::string const& s)
{
  return parse_document(s, FHiCLDriver::empty_units());
}

fhicl4::intermediate_table
fhicl4::parse_document(std::string const& s, unit_system const& units)
{
  std::istringstream is{s};
  lookup_policy policy;
  return parse_document(is, policy, units);
}

// ======================================================================

bool
fhicl4::parse_value_string(std::string const& s,
                           extended_value& result,
                           std::string& unparsed)
{
  return parse_value_string(s, result, unparsed, FHiCLDriver::empty_units());
}

bool
fhicl4::parse_value_string(std::string const& s,
                           extended_value& result,
                           std::string& unparsed,
                           unit_system const& units)
{
  try {
    fhicl4::bison::detail::value_parse value;
    fhicl4::FHiCLDriver drv;
    drv.current_source = "<value_string>";
    drv.units = &units;

    if (!parse_text(s, drv, &value)) {
      unparsed = s;
      return false;
    }

    // Use the reduced value's end, not the scanner cursor, which can include
    // trivia and lookahead. Flex counts bytes and starts a line only at LF.
    std::size_t offset{};
    for (int line = 1; line < value.end_line; ++line) {
      offset = s.find('\n', offset) + 1;
    }
    offset += static_cast<std::size_t>(value.end_column - 1);
    unparsed = s.substr(offset);
    result = std::move(value.result);
    return true;
  }
  catch (...) {
    unparsed = s;
    return false;
  }
}

// ======================================================================
