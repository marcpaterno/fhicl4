#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/test/test_unit_catalog.h"
#include "fhiclcpp4/unit_system.h"

#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace {
  namespace fs = std::filesystem;

  std::string
  quote(std::string_view value)
  {
    std::string result{"'"};
    for (char c : value) {
      result += c == '\'' ? "'\\''" : std::string(1, c);
    }
    return result + "'";
  }

  struct result {
    int status;
    std::string out;
    std::string err;
  };

  class fixture {
  public:
    fixture()
    {
      auto pattern =
        (fs::temp_directory_path() / "fhicl-cli-XXXXXXXXXX").string();
      std::vector<char> writable{pattern.begin(), pattern.end()};
      writable.push_back('\0');
      auto const* dir = mkdtemp(writable.data());
      if (!dir) {
        throw std::runtime_error{"mkdtemp failed"};
      }
      root = dir;
      try {
        fs::create_directory(root / "work");
        fs::create_directory(root / "search");
      }
      catch (...) {
        fs::remove_all(root);
        throw;
      }
    }

    ~fixture()
    {
      std::error_code ignored;
      fs::remove_all(root, ignored);
    }

    void
    write(fs::path const& path, std::string_view content) const
    {
      std::ofstream file{path, std::ios::binary};
      file.exceptions(std::ios::failbit | std::ios::badbit);
      file << content;
      file.close();
    }

    std::string
    read(fs::path const& path) const
    {
      std::ifstream file{path, std::ios::binary};
      file.exceptions(std::ios::badbit | std::ios::failbit);
      return {std::istreambuf_iterator<char>{file},
              std::istreambuf_iterator<char>{}};
    }

    result
    run(char const* variable,
        std::vector<std::string> const& prefix,
        std::initializer_list<std::string> args,
        fs::path const& input = "/dev/null") const
    {
      auto const* executable = std::getenv(variable);
      if (!executable || !fs::path{executable}.is_absolute() ||
          access(executable, X_OK) != 0) {
        throw std::runtime_error{std::string{variable} +
                                 " must name an absolute executable path"};
      }
      auto command =
        "ulimit -c 0; cd " + quote((root / "work").string()) +
        " && FHICL_FILE_PATH=" + quote((root / "search").string()) + " exec " +
        quote(executable);
      for (auto const& arg : prefix) {
        command += " " + quote(arg);
      }
      for (auto const& arg : args) {
        command += " " + quote(arg);
      }
      command += " < " + quote(input.string()) + " > " +
                 quote((root / "out").string()) + " 2> " +
                 quote((root / "err").string());
      auto const status = std::system(command.c_str());
      return {status, read(root / "out"), read(root / "err")};
    }

    result
    run(char const* variable,
        std::initializer_list<std::string> args,
        fs::path const& input = "/dev/null") const
    {
      return run(variable, {}, args, input);
    }

    fs::path root;
  };

  struct entry_point_spec {
    char const* label;
    char const* variable;
    std::vector<std::string> prefix;
  };

  void
  exited(result const& r, int code)
  {
    INFO("stdout: " << r.out << "\nstderr: " << r.err);
    REQUIRE(r.status != -1);
    REQUIRE(WIFEXITED(r.status));
    CHECK(WEXITSTATUS(r.status) == code);
  }

  void
  success(result const& r)
  {
    exited(r, 0);
    CHECK(r.err.empty());
  }

  void
  contains(std::string const& text, std::string_view part)
  {
    INFO("Looking for: " << part << "\nin: " << text);
    CHECK(text.find(part) != std::string::npos);
  }

  void
  line(std::string const& text, std::string_view expected)
  {
    contains("\n" + text, "\n" + std::string{expected} + "\n");
  }
}

TEST_CASE("fhicl-dump executable options and diagnostics")
{
  fixture f;
  auto const work = f.root / "work";
  auto const search = f.root / "search";
  f.write(work / "choice.fcl", "choice: working\n");
  f.write(search / "choice.fcl", "choice: search\n");
  fs::create_directory(f.root / "alternate");
  f.write(f.root / "alternate" / "choice.fcl", "choice: alternate\n");
  f.write(work / "root.fcl",
          "a: 1\r\n#include \"middle.fcl\"\r\n\r  parent: 2");
  f.write(work / "middle.fcl", "middle: 1\r#include \"leaf.fcl\"\n");
  f.write(work / "leaf.fcl", "leaf: 3\r\n\r\t  fixed: 4");
  f.write(work / "bad.fcl", "broken 4\n");
  for (auto const& target : {
         entry_point_spec{"stock fhicl-dump", "FHICL_DUMP_EXEC", {}},
         entry_point_spec{
           "wrapper fhicl_dump_main", "FHICL_CLI_WRAPPER_EXEC", {"dump"}},
       }) {
    CAPTURE(target.label);
    auto run = [&](std::initializer_list<std::string> args,
                   fs::path const& input = "/dev/null") {
      return f.run(target.variable, target.prefix, args, input);
    };

    DYNAMIC_SECTION("help and policies: " << target.label)
    {
      auto r = run({"--help"});
      success(r);
      contains(r.out, "fhicl-dump [-c] <file>");
      for (auto option : {"--supported-policies",
                          "--config",
                          "--output",
                          "--quiet",
                          "--annotate",
                          "--prefix-annotate",
                          "--lookup-policy",
                          "--path"}) {
        contains(r.out, option);
      }
      r = run({"-h"});
      success(r);
      contains(r.out, "fhicl-dump [-c] <file>");
      r = run({"--supported-policies"});
      success(r);
      for (auto policy :
           {"'after1'", "'all'", "'nonabsolute'", "'none'", "'permissive'"}) {
        contains(r.out, policy);
      }
    }

    DYNAMIC_SECTION("lookup and output control: " << target.label)
    {
      auto r = run({"--lookup-policy=permissive",
                    "--path",
                    search.string(),
                    "choice.fcl"});
      success(r);
      line(r.out, "choice: \"working\"");
      contains(r.out, "#   Policy : permissive");
      contains(r.out, "#   Path   : \"" + search.string() + "\"");
      r = run({"-l",
               "all",
               "-p",
               (f.root / "alternate").string() + ":",
               "-c",
               "choice.fcl"});
      success(r);
      line(r.out, "choice: \"alternate\"");
      contains(r.out, "#   Policy : all");
      r = run({"-l", "all", "-c", "choice.fcl"});
      success(r);
      line(r.out, "choice: \"search\"");
      r = run({"-l", "none", "root.fcl"});
      success(r);
      for (auto value :
           {"a: 1", "fixed: 4", "leaf: 3", "middle: 1", "parent: 2"}) {
        line(r.out, value);
      }
      CHECK(r.out.find("#KEY|") == std::string::npos);
      CHECK(r.out.find("#SRC|") == std::string::npos);
      CHECK(r.out.find("  # ") == std::string::npos);
      auto const raw = r.out;
      r = run({"-l",
               "none",
               "-c",
               "root.fcl",
               "-o",
               (f.root / "output.fcl").string()});
      success(r);
      CHECK(r.out.empty());
      CHECK(f.read(f.root / "output.fcl") == raw);
      r = run({"-l", "none", "-q", "root.fcl"});
      success(r);
      CHECK(r.out.empty());
      r = run({"-l",
               "none",
               "-q",
               "-o",
               (f.root / "quiet-output").string(),
               "root.fcl"});
      success(r);
      CHECK(r.out.empty());
      CHECK_FALSE(fs::exists(f.root / "quiet-output"));
      f.write(f.root / "stdin", "value: 17\n");
      r = run({"-l", "none", "-"}, f.root / "stdin");
      success(r);
      line(r.out, "value: 17");
    }

    DYNAMIC_SECTION("source annotations: " << target.label)
    {
      auto r = run({"-l", "none", "--annotate", "root.fcl"});
      success(r);
      for (auto entry : {"a: 1  # root.fcl:1",
                         "fixed: 4  # leaf.fcl:3",
                         "leaf: 3  # leaf.fcl:1",
                         "middle: 1  # middle.fcl:1",
                         "parent: 2  # root.fcl:4"}) {
        line(r.out, entry);
      }
      r = run({"-l", "none", "--prefix-annotate", "root.fcl"});
      success(r);
      for (auto entry : {"#KEY|a|\n#SRC|root.fcl:1|\na: 1\n",
                         "#KEY|fixed|\n#SRC|leaf.fcl:3|\nfixed: 4\n",
                         "#KEY|leaf|\n#SRC|leaf.fcl:1|\nleaf: 3\n",
                         "#KEY|middle|\n#SRC|middle.fcl:1|\nmiddle: 1\n",
                         "#KEY|parent|\n#SRC|root.fcl:4|\nparent: 2\n"}) {
        contains(r.out, entry);
      }
    }

    DYNAMIC_SECTION("failure diagnostics: " << target.label)
    {
      auto failure = [&](std::initializer_list<std::string> args,
                         std::string_view error) {
        auto r = run(args);
        INFO("stdout: " << r.out << "\nstderr: " << r.err);
        REQUIRE(r.status != -1);
        REQUIRE(WIFSIGNALED(r.status));
        CHECK(WTERMSIG(r.status) == SIGABRT);
        CHECK(r.out.empty());
        contains(r.err, error);
        return r;
      };
      failure({}, "Missing input configuration file");
      failure({"--not-a-real-option"}, "unrecognised option");
      failure({"-q", "-a", "root.fcl"}, "Cannot specify both '--quiet'");
      failure({"-a", "--prefix-annotate", "root.fcl"},
              "Cannot specify both '--annotate'");
      failure({"-l", "unknown", "root.fcl"}, "unknown");
      auto r = failure({"-l", "none", "bad.fcl"}, "syntax error");
      contains(r.err, "bad.fcl:1");
      contains(r.err, "broken 4");
      contains(r.err, "^");
      failure({"-l", "none", "missing.fcl"}, "missing.fcl");
      failure({"-l", "none", "-q", "bad.fcl"}, "syntax error");
    }
  }
}

TEST_CASE("fhicl-expand executable lookup policy and failures")
{
  fixture f;
  auto const work = f.root / "work";
  auto const search = f.root / "search";
  f.write(work / "first.fcl", "work-first\n");
  f.write(search / "first.fcl", "search-first\n");
  f.write(work / "second.fcl", "work-second\n");
  f.write(search / "second.fcl", "search-second\n");
  f.write(work / "include.fcl", "work-include\n");
  f.write(search / "include.fcl", "search-include\n");
  f.write(work / "broken.fcl", "#include \"missing-include.fcl\"\n");
  f.write(f.root / "stdin", "#include \"include.fcl\"\nstdin-tail\n");
  auto run = [&](std::initializer_list<std::string> args,
                 fs::path const& input = "/dev/null") {
    return f.run("FHICL_EXPAND_EXEC", args, input);
  };

  SECTION("help and policies")
  {
    auto r = run({"--help"});
    success(r);
    contains(r.out, "fhicl-expand <options> [files]");
    r = run({"--supported-policies"});
    success(r);
    for (auto policy :
         {"'after1'", "'all'", "'nonabsolute'", "'none'", "'permissive'"}) {
      contains(r.out, policy);
    }
    r = run({"-l", "none", "-i", "first.fcl"});
    success(r);
    CHECK(r.out == "work-first\n");
    r = run({"--not-a-real-option"});
    exited(r, 1);
    CHECK(r.out.empty());
    contains(r.err, "Error processing command line");
  }

  for (auto policy : {"after1", "permissive"}) {
    CAPTURE(policy);
    DYNAMIC_SECTION("multiple roots share lookup state: " << policy)
    {
      auto r = run({"-l", policy, "first.fcl", "second.fcl"});
      success(r);
      CHECK(r.out == "work-first\nsearch-second\n");
    }
    DYNAMIC_SECTION("explicit and default stdin: " << policy)
    {
      auto r = run({"-l", policy, "-", "second.fcl"}, f.root / "stdin");
      success(r);
      CHECK(r.out == "work-include\nstdin-tail\nsearch-second\n");
      r = run({"-l", policy}, f.root / "stdin");
      success(r);
      CHECK(r.out == "work-include\nstdin-tail\n");
    }
    DYNAMIC_SECTION("failed roots and stream redirection: " << policy)
    {
      auto r = run({"-l",
                    policy,
                    "-o",
                    (f.root / "selected-out").string(),
                    "-e",
                    (f.root / "selected-err").string(),
                    "missing-first.fcl",
                    "second.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      CHECK(r.err.empty());
      CHECK(f.read(f.root / "selected-out") == "search-second\n");
      REQUIRE(fs::exists(f.root / "selected-err"));
      auto diagnostic = f.read(f.root / "selected-err");
      contains(diagnostic, "Error for file: missing-first.fcl");
      contains(diagnostic,
               std::string_view{policy} == "after1" ?
                 "Can't locate or can't open specified file" :
                 "Can't find file");

      r = run(
        {"-l", policy, "missing-first.fcl", "second.fcl", "missing-last.fcl"});
      exited(r, 2);
      CHECK(r.out == "search-second\n");
      contains(r.err, "Error for file: missing-first.fcl");
      contains(r.err, "Error for file: missing-last.fcl");
      auto first = r.err.find("Error for file:");
      REQUIRE(first != std::string::npos);
      auto second = r.err.find("Error for file:", first + 1);
      REQUIRE(second != std::string::npos);
      CHECK(r.err.find("Error for file:", second + 1) == std::string::npos);

      r = run({"-l", policy, "broken.fcl", "second.fcl"});
      exited(r, 1);
      CHECK(r.out == "search-second\n");
      contains(r.err, "Error for file: broken.fcl");
      contains(r.err, "missing-include.fcl");
      contains(r.err, "included from line 1");
    }
  }
}

TEST_CASE("fhicl-get executable queries and diagnostics")
{
  fixture f;
  f.write(f.root / "search" / "config.fcl",
          "answer: 42\nitems: [1, 3]\ngroup: { alpha: true beta: \"text\" }\n");
  f.write(f.root / "work" / "choice.fcl", "answer: 1\n");
  f.write(f.root / "search" / "choice.fcl", "answer: 2\n");
  fs::create_directory(f.root / "alternate");
  f.write(f.root / "alternate" / "choice.fcl", "answer: 3\n");
  for (auto const& target : {
         entry_point_spec{"stock fhicl-get", "FHICL_GET_EXEC", {}},
         entry_point_spec{
           "wrapper fhicl_get_main", "FHICL_CLI_WRAPPER_EXEC", {"get"}},
       }) {
    CAPTURE(target.label);
    auto run = [&](std::initializer_list<std::string> args,
                   fs::path const& input = "/dev/null") {
      return f.run(target.variable, target.prefix, args, input);
    };

    DYNAMIC_SECTION("help and supported values: " << target.label)
    {
      auto r = run({"--help"});
      success(r);
      contains(r.out, "Usage: fhicl-get");
      r = run({"--supported-policies"});
      exited(r, 0);
      contains(r.out, "'after1'");
      contains(r.out, "'permissive'");
      r = run({"--supported-types"});
      exited(r, 0);
      contains(r.out, "'int'");
      contains(r.out, "'string'");
    }

    DYNAMIC_SECTION("query output and stdin: " << target.label)
    {
      auto r = run({"--lookup-policy",
                    "all",
                    "--lookup-path",
                    "FHICL_FILE_PATH",
                    "--atom-as",
                    "int",
                    "answer",
                    "config.fcl"});
      success(r);
      CHECK(r.out == "42\n");
      r = run({"--lookup-policy",
               "all",
               "--lookup-path",
               (f.root / "alternate").string() + ":",
               "--atom-as",
               "int",
               "answer",
               "choice.fcl"});
      success(r);
      CHECK(r.out == "3\n");
      r = run({"--atom-as", "int", "answer", "choice.fcl"});
      success(r);
      CHECK(r.out == "1\n");
      r = run({"--sequence-of", "int", "items", "config.fcl"});
      exited(r, 0);
      CHECK(r.out == "1\n3\n");
      r = run({"--names-in", "config.fcl"});
      exited(r, 0);
      CHECK(r.out == "answer\ngroup\nitems\n");
      r = run({"--names-in", "group", "config.fcl"});
      exited(r, 0);
      CHECK(r.out == "alpha\nbeta\n");
      r = run({"--names-in", "--allow-missing", "absent", "config.fcl"});
      success(r);
      CHECK(r.out.empty());
      r = run({"--atom-as", "int", "answer", "-"},
              f.root / "search" / "config.fcl");
      success(r);
      CHECK(r.out == "42\n");
    }

    DYNAMIC_SECTION("failure diagnostics: " << target.label)
    {
      auto r = run({"--unknown-option"});
      exited(r, 1);
      contains(r.err, "Error processing command line");
      CHECK(r.out.empty());
      r = run({"--atom-as", "int", "config.fcl"});
      exited(r, 1);
      contains(r.err, "A key must be specified");
      r = run({"--atom-as", "int", "--names-in", "answer", "config.fcl"});
      exited(r, 1);
      contains(r.err, "mutually exclusive");
      r = run({"--atom-as", "int", "absent", "config.fcl"});
      exited(r, 1);
      contains(r.err, "fully-qualified key 'absent' does not exist");
      r = run({"--sequence-of", "int", "answer", "config.fcl"});
      exited(r, 1);
      contains(r.err, "Type mismatch");
      contains(r.err, "answer");
    }
  }
}

TEST_CASE("fhicl-expand handles includes and unit expressions with zero unit "
          "flags")
{
  fixture f;
  auto const work = f.root / "work";
  auto const search = f.root / "search";
  f.write(search / "included_units.fcl",
          "energy: 500 keV\ngain: 0.25 mV / 1 ADC\n");
  f.write(work / "main_units.fcl",
          "#include \"included_units.fcl\"\nlength: 5 mm + 3 in\n");

  auto const r = f.run("FHICL_EXPAND_EXEC", {"main_units.fcl"});
  success(r);
  contains(r.out, "energy: 500 keV\n");
  contains(r.out, "gain: 0.25 mV / 1 ADC\n");
  contains(r.out, "length: 5 mm + 3 in\n");
}

TEST_CASE("fhicl-dump and fhicl-get support preloaded, plugin, and "
          "declarative units-file modes and --in-unit")
{
  fixture f;
  auto const work = f.root / "work";
  f.write(work / "units.fcl",
          "x: 81.2 mm\n"
          "sum_len: 5 mm + 3 in\n"
          "energy: 500 keV\n"
          "gain: 0.25 mV / 1 ADC\n"
          "sigma: 6500 pb\n"
          "area: 5 mm * 2 mm\n"
          "lumi: 100 fb^-1\n"
          "zero_bare: 0\n"
          "zero_len: 0 mm\n"
          "bare_num: 7\n"
          "lengths: [10 mm, 25 mm, 1 in, 0]\n"
          "empty_seq: []\n"
          "mixed_dim: [10 mm, 5 ns]\n"
          "mixed_bare: [10 mm, 7]\n"
          "nested: { pitch: 5.4 mm }\n");

  auto const mev_expected = fhicl4_test::make_hep_catalog(false);
  auto const gev_expected = fhicl4_test::make_hep_catalog(true);

  auto const mev_units_path = (f.root / "mev.units").string();
  auto const gev_units_path = (f.root / "gev.units").string();

  // Emit MeV declarative units file from statically preloaded wrapper (no
  // input config file required) and verify lossless match against C++ catalog.
  {
    auto const r = f.run("FHICL_CLI_WRAPPER_EXEC",
                         {"dump-mev", "--emit-units-file", mev_units_path});
    success(r);
    CHECK(r.out.empty());
    auto const emitted =
      fhicl4::unit_system::from_declarative_text(f.read(mev_units_path));
    CHECK_NOTHROW(mev_expected.verify_matches(emitted));
  }

  // Emit GeV declarative units file to stdout via '-' and verify match.
  {
    auto const r =
      f.run("FHICL_CLI_WRAPPER_EXEC", {"dump-gev", "--emit-units-file", "-"});
    success(r);
    f.write(gev_units_path, r.out);
    auto const emitted = fhicl4::unit_system::from_declarative_text(r.out);
    CHECK_NOTHROW(gev_expected.verify_matches(emitted));
    CHECK_THROWS_AS(mev_expected.verify_matches(emitted), fhicl4::exception);
  }

  // Emit units file alongside dumping a config file.
  {
    auto const side_units = (f.root / "side.units").string();
    auto const r =
      f.run("FHICL_CLI_WRAPPER_EXEC",
            {"dump-mev", "--emit-units-file", side_units, "units.fcl"});
    success(r);
    line(r.out, "energy: 0.5 MeV");
    auto const emitted =
      fhicl4::unit_system::from_declarative_text(f.read(side_units));
    CHECK_NOTHROW(mev_expected.verify_matches(emitted));
  }

  // Build deployment-mode specs for MeV and GeV catalogs.
  struct dump_mode {
    std::string label;
    char const* var;
    std::vector<std::string> prefix;
    std::string expected_energy;
  };
  std::vector<dump_mode> dump_modes{
    {"preloaded MeV wrapper",
     "FHICL_CLI_WRAPPER_EXEC",
     {"dump-mev"},
     "energy: 0.5 MeV"},
    {"preloaded GeV wrapper",
     "FHICL_CLI_WRAPPER_EXEC",
     {"dump-gev"},
     "energy: 0.0005 GeV"},
    {"stock fhicl-dump --units-file MeV",
     "FHICL_DUMP_EXEC",
     {"--units-file", mev_units_path},
     "energy: 0.5 MeV"},
    {"stock fhicl-dump --units-file GeV",
     "FHICL_DUMP_EXEC",
     {"--units-file", gev_units_path},
     "energy: 0.0005 GeV"},
  };

#ifdef FHICL4_TEST_HAS_UNIT_PLUGINS
  auto const* mev_plugin_env = std::getenv("FHICL_UNITS_MEV_PLUGIN");
  auto const* gev_plugin_env = std::getenv("FHICL_UNITS_GEV_PLUGIN");
  auto const* nosym_plugin_env = std::getenv("FHICL_UNITS_NOSYM_PLUGIN");
  REQUIRE(mev_plugin_env != nullptr);
  REQUIRE(gev_plugin_env != nullptr);
  REQUIRE(nosym_plugin_env != nullptr);
  std::string const mev_plugin{mev_plugin_env};
  std::string const gev_plugin{gev_plugin_env};
  std::string const nosym_plugin{nosym_plugin_env};

  dump_modes.push_back({"stock fhicl-dump --units-plugin MeV",
                        "FHICL_DUMP_EXEC",
                        {"--units-plugin", mev_plugin},
                        "energy: 0.5 MeV"});
  dump_modes.push_back({"stock fhicl-dump --units-plugin GeV",
                        "FHICL_DUMP_EXEC",
                        {"--units-plugin", gev_plugin},
                        "energy: 0.0005 GeV"});

  // Also test --emit-units-file from a plugin into a declarative units file.
  {
    auto const plugin_emitted = (f.root / "plugin-gev.units").string();
    auto const r = f.run(
      "FHICL_DUMP_EXEC",
      {"--units-plugin", gev_plugin, "--emit-units-file", plugin_emitted});
    success(r);
    CHECK(r.out.empty());
    auto const parsed =
      fhicl4::unit_system::from_declarative_text(f.read(plugin_emitted));
    CHECK_NOTHROW(gev_expected.verify_matches(parsed));
  }
#endif

  for (auto const& mode : dump_modes) {
    CAPTURE(mode.label);
    auto const r = f.run(mode.var, mode.prefix, {"units.fcl"});
    success(r);
    line(r.out, mode.expected_energy);
    line(r.out, "sum_len: 81.2 mm");
    line(r.out, "gain: 0.00025 V/ADC");
    line(r.out, "sigma: 6.5 nb");
    line(r.out, "area: 10 mm^2");
    line(r.out, "lumi: 100000000 1/nb");
  }

  // fhicl-dump error and mutual-exclusion diagnostics.
  auto dump_failed = [&](char const* var,
                         std::vector<std::string> const& prefix,
                         std::initializer_list<std::string> args,
                         std::string_view expected_err) {
    auto const r = f.run(var, prefix, args);
    INFO("stdout: " << r.out << "\nstderr: " << r.err);
    REQUIRE(r.status != -1);
    REQUIRE((WIFSIGNALED(r.status) ||
             (WIFEXITED(r.status) && WEXITSTATUS(r.status) != 0)));
    CHECK(r.out.empty());
    contains(r.err, expected_err);
  };

  dump_failed("FHICL_DUMP_EXEC", {}, {"units.fcl"}, "unknown unit");
  dump_failed("FHICL_CLI_WRAPPER_EXEC",
              {"dump-mev"},
              {"--units-file", mev_units_path, "units.fcl"},
              "statically preloaded");
  dump_failed("FHICL_CLI_WRAPPER_EXEC",
              {"dump-mev"},
              {"--emit-units-file", "-", "units.fcl"},
              "STDOUT");
  dump_failed(
    "FHICL_DUMP_EXEC",
    {},
    {"--units-file", (f.root / "does-not-exist.units").string(), "units.fcl"},
    "Failed to open units file");
  dump_failed(
    "FHICL_DUMP_EXEC",
    {},
    {"--units-plugin", (f.root / "missing-plugin.so").string(), "units.fcl"},
    "Failed to load units plugin");
#ifdef FHICL4_TEST_HAS_UNIT_PLUGINS
  dump_failed(
    "FHICL_DUMP_EXEC",
    {},
    {"--units-plugin", mev_plugin, "--units-file", mev_units_path, "units.fcl"},
    "Cannot specify both '--units-plugin' and '--units-file'");
  dump_failed("FHICL_CLI_WRAPPER_EXEC",
              {"dump-mev"},
              {"--units-plugin", mev_plugin, "units.fcl"},
              "statically preloaded");
  dump_failed("FHICL_DUMP_EXEC",
              {},
              {"--units-plugin", nosym_plugin, "units.fcl"},
              "fhicl_get_unit_system");
#endif

  // fhicl-get --in-unit across all three deployment modes.
  struct get_mode {
    std::string label;
    char const* var;
    std::vector<std::string> prefix;
  };
  std::vector<get_mode> get_modes{
    {"preloaded MeV wrapper", "FHICL_CLI_WRAPPER_EXEC", {"get-mev"}},
    {"preloaded GeV wrapper", "FHICL_CLI_WRAPPER_EXEC", {"get-gev"}},
    {"stock fhicl-get --units-file MeV",
     "FHICL_GET_EXEC",
     {"--units-file", mev_units_path}},
    {"stock fhicl-get --units-file GeV",
     "FHICL_GET_EXEC",
     {"--units-file", gev_units_path}},
  };
#ifdef FHICL4_TEST_HAS_UNIT_PLUGINS
  get_modes.push_back({"stock fhicl-get --units-plugin MeV",
                       "FHICL_GET_EXEC",
                       {"--units-plugin", mev_plugin}});
  get_modes.push_back({"stock fhicl-get --units-plugin GeV",
                       "FHICL_GET_EXEC",
                       {"--units-plugin", gev_plugin}});
#endif

  for (auto const& mode : get_modes) {
    CAPTURE(mode.label);
    auto run_get = [&](std::initializer_list<std::string> args) {
      return f.run(mode.var, mode.prefix, args);
    };

    // Scalar conversions.
    {
      auto const r = run_get({"--in-unit=cm", "x", "units.fcl"});
      success(r);
      CHECK(r.out == "8.12\n");
    }
    {
      auto const r = run_get({"--in-unit=MeV", "energy", "units.fcl"});
      success(r);
      CHECK(r.out == "0.5\n");
    }
    {
      auto const r = run_get({"--in-unit=GeV", "energy", "units.fcl"});
      success(r);
      CHECK(r.out == "0.0005\n");
    }
    {
      auto const r = run_get({"--in-unit=mV/ADC", "gain", "units.fcl"});
      success(r);
      CHECK(r.out == "0.25\n");
    }
    {
      auto const r = run_get({"--in-unit=1/nb", "lumi", "units.fcl"});
      success(r);
      CHECK(r.out == "100000000\n");
    }
    {
      auto const r = run_get({"--in-unit=fb^-1", "lumi", "units.fcl"});
      success(r);
      CHECK(r.out == "100\n");
    }
    {
      auto const r = run_get({"--in-unit=cm^2", "area", "units.fcl"});
      success(r);
      CHECK(r.out == "0.1\n");
    }
    {
      auto const r = run_get({"--in-unit=pb", "sigma", "units.fcl"});
      success(r);
      CHECK(r.out == "6500\n");
    }
    {
      auto const r = run_get({"--in-unit=mm", "nested.pitch", "units.fcl"});
      success(r);
      CHECK(r.out == "5.4\n");
    }
    {
      auto const r = run_get({"--in-unit=cm", "zero_bare", "units.fcl"});
      success(r);
      CHECK(r.out == "0\n");
    }
    {
      auto const r = run_get({"--in-unit=cm", "zero_len", "units.fcl"});
      success(r);
      CHECK(r.out == "0\n");
    }

    // Homogeneous quantity sequence and indexed element.
    {
      auto const r = run_get({"--in-unit=cm", "lengths", "units.fcl"});
      success(r);
      CHECK(r.out == "1\n2.5\n2.54\n0\n");
    }
    {
      auto const r = run_get({"--in-unit=cm", "empty_seq", "units.fcl"});
      success(r);
      CHECK(r.out.empty());
    }
    {
      auto const r = run_get({"--in-unit=cm", "lengths[2]", "units.fcl"});
      success(r);
      CHECK(r.out == "2.54\n");
    }

    // Incompatible dimensions and specialized kind separation.
    {
      auto const r = run_get({"--in-unit=ns", "x", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "Incompatible dimensions");
    }
    {
      auto const r = run_get({"--in-unit=ns", "zero_len", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "Incompatible dimensions");
    }
    {
      auto const r = run_get({"--in-unit=nb", "area", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "Incompatible dimensions");
    }
    {
      auto const r = run_get({"--in-unit=mm^2", "sigma", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "Incompatible dimensions");
    }

    // Missing units on bare non-zero number, mixed sequences, and tables.
    {
      auto const r = run_get({"--in-unit=cm", "bare_num", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "expected quantity value");
    }
    {
      auto const r = run_get({"--in-unit=cm", "mixed_dim", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "Incompatible dimensions");
    }
    {
      auto const r = run_get({"--in-unit=cm", "mixed_bare", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "expected quantity value");
    }
    {
      auto const r = run_get({"--in-unit=cm", "nested", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "table");
    }

    // Reject --atom-as=double and --sequence-of=double on unit-bearing
    // quantities.
    {
      auto const r = run_get({"--atom-as=double", "x", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "quantity");
    }
    {
      auto const r = run_get({"--sequence-of=double", "lengths", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "quantity");
    }

    // Unknown target unit and dimensionless target unit.
    {
      auto const r = run_get({"--in-unit=qs", "x", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "Unknown unit 'qs'");
    }
    {
      auto const r = run_get({"--in-unit=1", "x", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "dimensionless");
    }

    // Mutually exclusive query flags with --in-unit.
    {
      auto const r =
        run_get({"--in-unit=cm", "--atom-as=double", "x", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "mutually exclusive");
    }
    {
      auto const r = run_get({"--in-unit=cm", "--names-in", "x", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "mutually exclusive");
    }
    {
      auto const r = run_get(
        {"--in-unit=cm", "--sequence-of=double", "lengths", "units.fcl"});
      exited(r, 1);
      CHECK(r.out.empty());
      contains(r.err, "mutually exclusive");
    }
  }

  // fhicl-get missing catalog and unit-flag mutual exclusion checks.
  {
    auto const r = f.run("FHICL_GET_EXEC", {"--in-unit=cm", "x", "units.fcl"});
    exited(r, 1);
    CHECK(r.out.empty());
    contains(r.err, "no unit catalog is active");
  }
  {
    auto const r = f.run("FHICL_CLI_WRAPPER_EXEC",
                         {"get-mev",
                          "--units-file",
                          mev_units_path,
                          "--in-unit=cm",
                          "x",
                          "units.fcl"});
    exited(r, 1);
    CHECK(r.out.empty());
    contains(r.err, "statically preloaded");
  }
#ifdef FHICL4_TEST_HAS_UNIT_PLUGINS
  {
    auto const r = f.run("FHICL_GET_EXEC",
                         {"--units-plugin",
                          mev_plugin,
                          "--units-file",
                          mev_units_path,
                          "--in-unit=cm",
                          "x",
                          "units.fcl"});
    exited(r, 1);
    CHECK(r.out.empty());
    contains(r.err, "Cannot specify both '--units-plugin' and '--units-file'");
  }
  {
    auto const r = f.run("FHICL_CLI_WRAPPER_EXEC",
                         {"get-mev",
                          "--units-plugin",
                          mev_plugin,
                          "--in-unit=cm",
                          "x",
                          "units.fcl"});
    exited(r, 1);
    CHECK(r.out.empty());
    contains(r.err, "statically preloaded");
  }
#endif
}
