#include "fhiclcpp4/detail/document_source.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/lookup_policy.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <utility>

namespace fs = std::filesystem;

namespace {
  using fhicl4::error;
  using fhicl4::exception;
  using mode = fhicl4::lookup_policy::mode;

  struct policy_description {
    std::string_view name;
    mode selection;
    std::string_view help;
  };

  constexpr policy_description policies[]{
    {"after1",
     mode::after1,
     "No lookup for the first file, and only lookup is performed\n"
     "     for all subsequent files."},
    {"all",
     mode::all,
     "Lookup is performed for all files presented to the filepath-\n"
     "     making object."},
    {"nonabsolute",
     mode::nonabsolute,
     "Lookup is performed only for files that are not absolute--\n"
     "     i.e. file names not beginning with the '/' character."},
    {"none", mode::none, "No lookup is done for any files."},
    {"permissive",
     mode::permissive,
     "The first file can be an absolute path, a path relative to '.',\n"
     "     or a path that can be looked up; all subsequent files must be\n"
     "     looked up. This is also known as "
     "first-absolute-or-lookup-with-dot."}};

  std::string
  candidate_path(std::string const& directory, std::string const& filename)
  {
    // Search even when filename starts with '/' in the lookup-only modes.
    // Do not normalize '.' or '..': reported paths are used in annotations.
    std::string result = directory + '/' + filename;
    result.erase(
      std::unique(result.begin(),
                  result.end(),
                  [](char a, char b) { return a == '/' && b == '/'; }),
      result.end());
    return result;
  }

  bool
  exists(std::string const& filename)
  {
    std::error_code ec;
    return fs::exists(filename, ec);
  }
}

fhicl4::lookup_policy::lookup_policy(mode selection, std::string paths)
  : mode_{selection}
{
  if (mode_ == mode::none)
    return;

  if (!paths.empty() && paths.find(':') == std::string::npos) {
    if (auto const* value = std::getenv(paths.c_str())) {
      if (mode_ != mode::permissive || *value)
        paths = value;
    } else if (mode_ != mode::permissive) {
      throw exception(error::cant_find)
        << "Can't find an environment variable named \"" << paths << '"';
    }
  }

  for (auto start = paths.find_first_not_of(':'); start != std::string::npos;) {
    auto const end = paths.find(':', start);
    directories_.push_back(paths.substr(start, end - start));
    start = paths.find_first_not_of(':', end);
  }
  if (directories_.empty())
    directories_.emplace_back();
}

fhicl4::lookup_policy
fhicl4::lookup_policy::from_name(std::string_view name, std::string paths)
{
  for (auto const& policy : policies) {
    if (policy.name == name)
      return lookup_policy{policy.selection, std::move(paths)};
  }
  throw exception(error::other,
                  "An unsupported file-lookup policy was selected.")
    << " Policy: '" << name << "'.";
}

std::string
fhicl4::lookup_policy::help_message()
{
  std::string result{"\nThe following file-lookup policies are supported:\n"};
  for (auto const& policy : policies) {
    result.append("\n  '").append(policy.name).append("'\n     ");
    result.append(policy.help).append("\n");
  }
  return result + '\n';
}

std::string
fhicl4::lookup_policy::operator()(std::string const& filename)
{
  auto const first = (mode_ == mode::after1 || mode_ == mode::permissive) &&
                     std::exchange(first_, false);
  auto const absolute = filename.starts_with('/');
  if (mode_ == mode::none || (first && mode_ == mode::after1) ||
      (absolute &&
       (mode_ == mode::nonabsolute || (first && mode_ == mode::permissive))))
    return filename;

  if (!filename.empty()) {
    if (first && mode_ == mode::permissive) {
      auto candidate = candidate_path("./", filename);
      if (exists(candidate))
        return candidate;
    }
    for (auto const& directory : directories_) {
      if (first && mode_ == mode::permissive && directory.empty())
        continue;
      auto candidate = candidate_path(directory, filename);
      if (exists(candidate))
        return candidate;
    }
  }
  throw exception(error::cant_find) << "Can't find file \"" << filename << '"';
}

using fhicl4::detail::document_source;

document_source::document_source(std::string const& filename,
                                 lookup_policy& policy)
{
  load_file(filename, policy, std::nullopt);
}

document_source::document_source(std::istream& input, lookup_policy& policy)
{
  files_.push_back({"-", std::nullopt});
  load_stream(input, policy, files_.size() - 1);
}

void
document_source::load_file(std::string const& filename,
                           lookup_policy& policy,
                           std::optional<location> parent)
{
  auto const use_stdin = filename == "-";
  auto const filepath = [&] {
    try {
      return use_stdin ? filename : policy(filename);
    }
    catch (exception const& e) {
      if (!parent)
        throw;
      throw exception(e.categoryCode(), "Unable to resolve #include:", e)
        << backtrace(parent);
    }
  }();

  // Resolve aliases only for cycle detection; keep the lookup spelling for
  // annotations and diagnostics. A later, non-recursive include is allowed.
  std::error_code ec;
  auto const canonical = use_stdin ? fs::path{} : fs::canonical(filepath, ec);
  auto const identity =
    use_stdin ? std::string{} : (ec ? filepath : canonical.string());
  if (std::ranges::find(active_files_, identity) != active_files_.end()) {
    throw exception(error::parse_error, "Recursive #include directive:")
      << filename << " => " << filepath << backtrace(parent);
  }

  std::ifstream file;
  if (!use_stdin)
    file.open(filepath);
  std::istream& input = use_stdin ? std::cin : file;
  if (!input) {
    throw exception(error::cant_find,
                    "Can't locate or can't open specified file:")
      << filename << " => " << filepath << backtrace(parent);
  }

  active_files_.push_back(identity);
  files_.push_back({filepath, parent});
  load_stream(input, policy, files_.size() - 1);
  active_files_.pop_back();
}

void
document_source::load_stream(std::istream& input,
                             lookup_policy& policy,
                             std::size_t file)
{
  auto const read_error = [&] {
    return exception(error::cant_find, "Can't read from supplied input stream:")
           << files_[file].name << backtrace(files_[file].included_from);
  };
  if (!input)
    throw read_error();

  // Read the entire source before following directives. In particular, an
  // include of '-' must not consume the tail of the stream being expanded.
  std::vector<std::string> input_lines;
  for (std::string line; std::getline(input, line);)
    input_lines.push_back(std::move(line));
  if (input.bad() || !input.eof())
    throw read_error();

  auto line_number = std::size_t{};
  auto const process_line = [&](std::string_view line) {
    location const origin{file, ++line_number};
    if (!line.starts_with("#include")) {
      lines_.push_back({text_.size(), origin});
      text_.append(line).push_back('\n');
      return;
    }

    line = line.substr(0, line.find_last_not_of(" \t\r\n") + 1);
    constexpr std::string_view prefix{"#include \""};
    if (!line.starts_with(prefix) || line.size() <= prefix.size() + 1 ||
        !line.ends_with('"')) {
      throw exception(error::parse_error, "Malformed #include directive:")
        << line << "\n at line " << line_number << " of file "
        << files_[file].name << backtrace(files_[file].included_from);
    }
    load_file(
      std::string{line.substr(prefix.size(), line.size() - prefix.size() - 1)},
      policy,
      origin);
  };

  for (auto const& line : input_lines) {
    // CR and LF delimit lines; a trailing CR before LF is not a second line.
    auto rest = std::string_view{line};
    auto cr = rest.find('\r');
    while (cr != std::string_view::npos) {
      process_line(rest.substr(0, cr));
      rest.remove_prefix(cr + 1);
      cr = rest.find('\r');
    }
    if (!rest.empty() || line.empty())
      process_line(rest);
  }
}

std::string
document_source::backtrace(std::optional<location> parent) const
{
  std::string result;
  while (parent) {
    auto const& file = files_[parent->file];
    result += "\nincluded from line " + std::to_string(parent->line) +
              " of file \"" + file.name + '"';
    parent = file.included_from;
  }
  return result;
}

document_source::source_line_entry
document_source::entry_at(std::size_t offset) const
{
  if (offset == text_.size())
    return {offset, {0, 0}};
  auto const next =
    std::ranges::upper_bound(lines_, offset, {}, &source_line_entry::offset);
  return *std::prev(next);
}

std::string
document_source::source_info(location loc) const
{
  return files_[loc.file].name + ':' + std::to_string(loc.line);
}

std::string
document_source::src_whereis(const_iterator pos) const
{
  return source_info(entry_at(pos - begin()).origin);
}

std::string
document_source::highlighted_whereis(const_iterator pos) const
{
  auto const offset = static_cast<std::size_t>(pos - begin());
  auto const [start, origin] = entry_at(offset);
  auto const& file = files_[origin.file];
  auto const column = offset - start;
  return "line " + std::to_string(origin.line) + ", character " +
         std::to_string(column + 1) + ", of file \"" + file.name + '"' +
         backtrace(file.included_from) + "\n\n" +
         text_.substr(start, text_.find('\n', start) - start) + '\n' +
         std::string(column, ' ') + '^';
}

std::string
document_source::source_info(std::size_t expanded_line) const
{
  return source_info(expanded_line > 0 && expanded_line <= lines_.size() ?
                       lines_[expanded_line - 1].origin :
                       location{0, 0});
}

std::string
document_source::diagnostic_context(std::size_t expanded_line,
                                    std::size_t column) const
{
  auto const indexed = expanded_line > 0 && expanded_line <= lines_.size();
  auto const origin =
    indexed ? lines_[expanded_line - 1].origin : location{0, expanded_line};
  std::string_view excerpt;
  if (indexed) {
    auto const start = lines_[expanded_line - 1].offset;
    auto const end = expanded_line < lines_.size() ?
                       lines_[expanded_line].offset :
                       text_.size();
    excerpt = std::string_view{text_}.substr(start, end - start - 1);
  }

  // Document diagnostics point to the first non-whitespace byte of the line.
  auto const first = excerpt.find_first_not_of(" \t\r");
  column = first == std::string_view::npos ? column : first + 1;
  return " (detected at or near line " + std::to_string(origin.line) +
         ", character " + std::to_string(column) + ')' +
         backtrace(files_[origin.file].included_from) + "\n\n" +
         std::string{excerpt} + '\n' + std::string(column - 1, ' ') + '^';
}
