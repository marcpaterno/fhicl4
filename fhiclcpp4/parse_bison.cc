// ======================================================================
//
// parse_bison — Bison/Flex-based FHiCL parser implementation
//
// ======================================================================

#include "fhiclcpp4/parse_bison.h"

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
    fhicl4::bison::Parser parser{scanner.handle(), drv, single_value};
    return parser.parse() == 0 && !drv.parse_failed;
  }

  fhicl4::intermediate_table
  parse_document_bison(document_source const& source)
  {
    fhicl4::FHiCLDriver drv;
    drv.source = &source;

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
fhicl4::bison::parse_document(std::string const& filename,
                              lookup_policy& policy)
{
  return parse_document_bison(document_source{filename, policy});
}

fhicl4::intermediate_table
fhicl4::bison::parse_document(std::istream& is, lookup_policy& policy)
{
  return parse_document_bison(document_source{is, policy});
}

fhicl4::intermediate_table
fhicl4::bison::parse_document(std::string const& s)
{
  std::istringstream is{s};
  lookup_policy policy;
  return fhicl4::bison::parse_document(is, policy);
}

// ======================================================================

bool
fhicl4::bison::parse_value_string(std::string const& s,
                                  extended_value& result,
                                  std::string& unparsed)
{
  try {
    fhicl4::bison::detail::value_parse value;
    fhicl4::FHiCLDriver drv;
    drv.current_source = "<value_string>";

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
