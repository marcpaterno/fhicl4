#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/test/mp_units/test_mp_units_catalog.h"
#include "fhiclcpp4/unit_system.h"

#include <catch2/catch_test_macros.hpp>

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
  shell_quote(std::string_view const value)
  {
    std::string out{"'"};
    for (char const c : value) {
      if (c == '\'') {
        out += "'\\''";
      } else {
        out.push_back(c);
      }
    }
    out.push_back('\'');
    return out;
  }

  struct cli_result {
    int status{-1};
    std::string out;
    std::string err;

    [[nodiscard]] bool
    succeeded() const noexcept
    {
      return status != -1 && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }

    [[nodiscard]] bool
    failed() const noexcept
    {
      return status != -1 && (WIFSIGNALED(status) ||
                              (WIFEXITED(status) && WEXITSTATUS(status) != 0));
    }
  };

  class temp_cli_dir {
  public:
    temp_cli_dir()
    {
      auto pattern =
        (fs::temp_directory_path() / "fhicl-mp-cli-XXXXXXXXXX").string();
      std::vector<char> buf{pattern.begin(), pattern.end()};
      buf.push_back('\0');
      char const* created = mkdtemp(buf.data());
      if (!created) {
        throw std::runtime_error{"mkdtemp failed"};
      }
      root = created;
    }

    ~temp_cli_dir()
    {
      std::error_code ec;
      fs::remove_all(root, ec);
    }

    void
    write(fs::path const& path, std::string_view const text) const
    {
      std::ofstream out{path, std::ios::binary};
      out.exceptions(std::ios::failbit | std::ios::badbit);
      out << text;
    }

    std::string
    read(fs::path const& path) const
    {
      std::ifstream in{path, std::ios::binary};
      in.exceptions(std::ios::failbit | std::ios::badbit);
      return {std::istreambuf_iterator<char>{in},
              std::istreambuf_iterator<char>{}};
    }

    cli_result
    run(char const* env_var, std::initializer_list<std::string> args) const
    {
      char const* exe = std::getenv(env_var);
      REQUIRE(exe != nullptr);
      REQUIRE(access(exe, X_OK) == 0);
      auto const out_path = root / "stdout.txt";
      auto const err_path = root / "stderr.txt";
      std::string cmd = "ulimit -c 0; cd " + shell_quote(root.string()) +
                        " && exec " + shell_quote(exe);
      for (auto const& arg : args) {
        cmd += ' ';
        cmd += shell_quote(arg);
      }
      cmd += " </dev/null >" + shell_quote(out_path.string()) + " 2>" +
             shell_quote(err_path.string());
      int const status = std::system(cmd.c_str());
      return {status, read(out_path), read(err_path)};
    }

    fs::path root;
  };

} // namespace

TEST_CASE("End-to-end CLI tools load mp-units --units-plugin, emit matching "
          ".units files, and enforce specialized kinds in --in-unit")
{
  char const* mev_plugin_env = std::getenv("FHICL_MP_UNITS_MEV_PLUGIN");
  char const* gev_plugin_env = std::getenv("FHICL_MP_UNITS_GEV_PLUGIN");
  REQUIRE(mev_plugin_env != nullptr);
  REQUIRE(gev_plugin_env != nullptr);
  std::string const mev_plugin{mev_plugin_env};
  std::string const gev_plugin{gev_plugin_env};

  temp_cli_dir dir;
  dir.write(dir.root / "physics.fcl",
            R"(BEGIN_PROLOG
  pad_w: 5 mm
  pad_h: 2 mm
END_PROLOG
threshold: 500 keV
beam_momentum: 1.5 GeV/c
pad_area: @local::pad_w * @local::pad_h
sigma_direct: 6.5 nb
sigma_from_pb: 6500 pb
lumi: 100 fb^-1
expected_events: 6.5 nb * 100 fb^-1
opening_angle: 30 deg
adc_pedestal: 400 ADC
adc_gain: 0.25 mV/ADC
)");

  // 1. fhicl-dump with MeV and GeV mp-units plugins.
  {
    auto const r_mev =
      dir.run("FHICL_DUMP_EXEC", {"--units-plugin", mev_plugin, "physics.fcl"});
    INFO("stderr: " << r_mev.err);
    REQUIRE(r_mev.succeeded());
    CHECK(r_mev.err.empty());
    CHECK(r_mev.out.contains("threshold: 0.5 MeV\n"));
    CHECK(r_mev.out.contains("beam_momentum: 1500 MeV/c\n"));
    CHECK(r_mev.out.contains("pad_area: 10 mm^2\n"));
    CHECK(r_mev.out.contains("sigma_direct: 6.5 nb\n"));
    CHECK(r_mev.out.contains("sigma_from_pb: 6.5 nb\n"));
    CHECK(r_mev.out.contains("lumi: 100000000 1/nb\n"));
    CHECK(r_mev.out.contains("expected_events: 6.5e8\n"));
    CHECK(r_mev.out.contains("adc_pedestal: 400 ADC\n"));
    CHECK(r_mev.out.contains("adc_gain: 0.00025 V/ADC\n"));

    auto const r_gev =
      dir.run("FHICL_DUMP_EXEC", {"--units-plugin", gev_plugin, "physics.fcl"});
    INFO("stderr: " << r_gev.err);
    REQUIRE(r_gev.succeeded());
    CHECK(r_gev.err.empty());
    CHECK(r_gev.out.contains("threshold: 0.0005 GeV\n"));
    CHECK(r_gev.out.contains("beam_momentum: 1.5 GeV/c\n"));
    CHECK(r_gev.out.contains("sigma_direct: 6.5 nb\n"));
    CHECK(r_gev.out.contains("pad_area: 10 mm^2\n"));
  }

  // 2. fhicl-dump --emit-units-file and unit_system::verify_matches.
  auto const mev_units_file = (dir.root / "mev.units").string();
  {
    auto const r_emit = dir.run(
      "FHICL_DUMP_EXEC",
      {"--units-plugin", mev_plugin, "--emit-units-file", mev_units_file});
    INFO("stderr: " << r_emit.err);
    REQUIRE(r_emit.succeeded());
    CHECK(r_emit.out.empty());

    auto const emitted =
      fhicl4::unit_system::from_declarative_text(dir.read(mev_units_file));
    CHECK_NOTHROW(fhicl4_mp_test::mev_catalog().verify_matches(emitted));
    CHECK_NOTHROW(emitted.verify_matches(fhicl4_mp_test::mev_catalog()));
    CHECK_THROWS_AS(fhicl4_mp_test::gev_catalog().verify_matches(emitted),
                    fhicl4::exception);

    auto const r_file = dir.run(
      "FHICL_DUMP_EXEC", {"--units-file", mev_units_file, "physics.fcl"});
    REQUIRE(r_file.succeeded());
    CHECK(r_file.out.contains("sigma_direct: 6.5 nb\n"));
    CHECK(r_file.out.contains("pad_area: 10 mm^2\n"));
    CHECK(r_file.out.contains("adc_gain: 0.00025 V/ADC\n"));
  }

  // 3. Parse-time failure when mixing Area and CrossSection in fhicl-dump.
  dir.write(dir.root / "bad_mix.fcl", "bad: 10 mm^2 + 6.5 nb\n");
  {
    auto const r_bad =
      dir.run("FHICL_DUMP_EXEC", {"--units-plugin", mev_plugin, "bad_mix.fcl"});
    CHECK(r_bad.failed());
    CHECK(r_bad.out.empty());
  }

  // 4. fhicl-get --in-unit with both --units-plugin and emitted --units-file.
  for (auto const& [mode_flag, mode_arg] :
       std::vector<std::pair<std::string, std::string>>{
         {"--units-plugin", mev_plugin}, {"--units-file", mev_units_file}}) {
    CAPTURE(mode_flag);

    // --in-unit=pb succeeds on 6.5 nb -> 6500
    {
      auto const r = dir.run(
        "FHICL_GET_EXEC",
        {mode_flag, mode_arg, "--in-unit=pb", "sigma_direct", "physics.fcl"});
      INFO("stderr: " << r.err);
      REQUIRE(r.succeeded());
      CHECK(r.out == "6500\n");
    }

    // --in-unit=mm^2 fails on 6.5 nb (specialized kind mismatch)
    {
      auto const r = dir.run(
        "FHICL_GET_EXEC",
        {mode_flag, mode_arg, "--in-unit=mm^2", "sigma_direct", "physics.fcl"});
      CHECK(r.failed());
      CHECK(r.out.empty());
      CHECK(r.err.contains("Incompatible dimensions"));
    }

    // --in-unit=nb fails on 10 mm^2 (specialized kind mismatch)
    {
      auto const r = dir.run(
        "FHICL_GET_EXEC",
        {mode_flag, mode_arg, "--in-unit=nb", "pad_area", "physics.fcl"});
      CHECK(r.failed());
      CHECK(r.out.empty());
      CHECK(r.err.contains("Incompatible dimensions"));
    }

    // --in-unit=cm^2 succeeds on 10 mm^2 -> 0.1
    {
      auto const r = dir.run(
        "FHICL_GET_EXEC",
        {mode_flag, mode_arg, "--in-unit=cm^2", "pad_area", "physics.fcl"});
      REQUIRE(r.succeeded());
      CHECK(r.out == "0.1\n");
    }

    // --in-unit=deg on opening_angle -> 30, --in-unit=V/ADC on adc_gain ->
    // 0.00025
    {
      auto const r_deg = dir.run(
        "FHICL_GET_EXEC",
        {mode_flag, mode_arg, "--in-unit=deg", "opening_angle", "physics.fcl"});
      REQUIRE(r_deg.succeeded());
      CHECK(r_deg.out == "30\n");

      auto const r_gain = dir.run(
        "FHICL_GET_EXEC",
        {mode_flag, mode_arg, "--in-unit=V/ADC", "adc_gain", "physics.fcl"});
      REQUIRE(r_gain.succeeded());
      CHECK(r_gain.out == "0.00025\n");
    }

    // Cancelled dimensionless expected_events reads cleanly via
    // --atom-as=double
    {
      auto const r = dir.run("FHICL_GET_EXEC",
                             {mode_flag,
                              mode_arg,
                              "--atom-as=double",
                              "expected_events",
                              "physics.fcl"});
      REQUIRE(r.succeeded());
      CHECK(std::stod(r.out) == 6.5e8);
    }
  }
}
