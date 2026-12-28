#ifndef FHICLCPP4_DETAIL_DOCUMENT_SOURCE_H
#define FHICLCPP4_DETAIL_DOCUMENT_SOURCE_H

#include <cstddef>
#include <iosfwd>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fhicl4 {
  class lookup_policy;
}

namespace fhicl4::detail {
  // Expanded text with one location per emitted line. Include directives
  // themselves are not emitted but are retained as a chain of source sites.
  class document_source {
  public:
    using const_iterator = std::string::const_iterator;

    document_source(std::string const& filename, lookup_policy& policy);
    document_source(std::istream& input, lookup_policy& policy);

    std::string const&
    text() const
    {
      return text_;
    }
    const_iterator
    begin() const
    {
      return text_.begin();
    }
    const_iterator
    end() const
    {
      return text_.end();
    }

    std::string src_whereis(const_iterator pos) const;
    std::string highlighted_whereis(const_iterator pos) const;
    std::string source_info(std::size_t expanded_line) const;
    std::string diagnostic_context(std::size_t expanded_line,
                                   std::size_t column) const;

  private:
    struct location {
      std::size_t file;
      std::size_t line;
    };
    struct source_file {
      std::string name;
      std::optional<location> included_from;
    };
    struct source_line_entry {
      std::size_t offset;
      location origin;
    };

    void load_file(std::string const& filename,
                   lookup_policy& policy,
                   std::optional<location> parent);
    void load_stream(std::istream& input,
                     lookup_policy& policy,
                     std::size_t file);
    std::string backtrace(std::optional<location> parent) const;
    std::string source_info(location loc) const;
    source_line_entry entry_at(std::size_t offset) const;

    std::string text_{};
    std::vector<source_file> files_{{"<end>", std::nullopt}};
    std::vector<source_line_entry> lines_{};
    std::vector<std::string> active_files_{};
  };
}

#endif // FHICLCPP4_DETAIL_DOCUMENT_SOURCE_H
