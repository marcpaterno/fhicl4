// ======================================================================
//
// parse_bison — Bison/Flex-based FHiCL parser implementation
//
// ======================================================================

#include "fhiclcpp/parse_bison.h"

#include "cetlib/filepath_maker.h"
#include "cetlib/includer.h"
#include "fhiclcpp/FHiCLDriver.h"
#include "fhiclcpp/exception.h"
#include "fhiclcpp/extended_value.h"
#include "fhiclcpp/intermediate_table.h"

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

  // Returns true if 'text' was parsed into 'drv.tbl' without error.
  bool
  parse_text(std::string const& text, fhicl::FHiCLDriver& drv)
  {
    Scanner scanner{text};
    fhicl::bison::Parser parser{scanner.handle(), drv};
    return parser.parse() == 0 && !drv.parse_failed;
  }

  fhicl::intermediate_table
  parse_document_bison(cet::includer s)
  {
    // Slurp the includer contents into a contiguous string.
    std::string const text(s.begin(), s.end());

    fhicl::FHiCLDriver drv;
    drv.current_source = s.src_whereis(s.begin());
    drv.input_text = text;

    if (!parse_text(text, drv)) {
      throw fhicl::exception(fhicl::error::parse_error)
        << "FHiCL parse error:\n"
        << drv.error_message << "\n";
    }

    return std::move(drv.tbl);
  }
} // anonymous namespace

// ======================================================================

fhicl::intermediate_table
fhicl::bison::parse_document(std::string const& filename,
                             cet::filepath_maker& maker)
{
  return parse_document_bison(cet::includer{filename, maker});
}

fhicl::intermediate_table
fhicl::bison::parse_document(std::istream& is, cet::filepath_maker& maker)
{
  return parse_document_bison(cet::includer(is, maker));
}

fhicl::intermediate_table
fhicl::bison::parse_document(std::string const& s)
{
  std::istringstream is{s};
  cet::filepath_maker m;
  return parse_document(is, m);
}

// ======================================================================

bool
fhicl::bison::parse_value_string(std::string const& s,
                                 extended_value& result,
                                 std::string& unparsed)
{
  // Wrap the value in a synthetic assignment so the document parser
  // can handle it.
  std::string const wrapped = "__tmpval__:" + s;

  try {
    fhicl::FHiCLDriver drv;
    drv.current_source = "<value_string>";

    if (!parse_text(wrapped, drv)) {
      unparsed = s;
      return false;
    }

    // Extract the value that was inserted under "__tmpval__"
    result = drv.tbl.find("__tmpval__");
    unparsed.clear();
    return true;
  }
  catch (...) {
    unparsed = s;
    return false;
  }
}

// ======================================================================
