
#include <catch2/catch_test_macros.hpp>

#include "tools/fhicl_get_impl.h"
#include "tools/fhicl_get_main.h"

#include <initializer_list>
#include <iostream>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

using fhicl4::detail::fhicl_get_impl;
using fhicl4::fhicl_get_main;

namespace {
  class redirect_streams {
  public:
    ~redirect_streams()
    {
      std::cout.rdbuf(oldstdout_);
      std::cerr.rdbuf(oldstderr_);
    }

    auto
    stdout() const
    {
      return stdout_.str();
    }
    auto
    stderr() const
    {
      return stderr_.str();
    }

  private:
    std::stringstream stdout_{};
    std::stringstream stderr_{};
    std::streambuf* oldstdout_{std::cout.rdbuf(stdout_.rdbuf())};
    std::streambuf* oldstderr_{std::cerr.rdbuf(stderr_.rdbuf())};
  };

  auto
  run(std::vector<char const*> args)
  {
    args.insert(begin(args), "fhicl-get");
    redirect_streams sentry{};
    auto const rc = fhicl_get_impl(size(args), const_cast<char**>(data(args)));
    return make_tuple(rc, sentry.stdout(), sentry.stderr());
  }
}

TEST_CASE("fhicl-get-test/fhicl_get_test/no_arguments")
{
  auto const [rc, stdout, stderr] = run({});
  CHECK(rc == 1);
  CHECK(stdout == "");
  CHECK(stderr.find("Missing input configuration file.") != std::string::npos);
}

TEST_CASE("fhicl-get-test/fhicl_get_test/help_message")
{
  auto const [rc, stdout, stderr] = run({"-h"});
  CHECK(rc == 0);
  CHECK(stdout.find("Usage: fhicl-get [options] [key] <file>") !=
        std::string::npos);
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/supported_policies")
{
  auto const [rc, stdout, stderr] = run({"--supported-policies"});
  CHECK(rc == 0);
  for (auto const* description :
       {"'after1'\n     No lookup for the first file, and only lookup is "
        "performed\n"
        "     for all subsequent files.\n",
        "'all'\n     Lookup is performed for all files presented to the "
        "filepath-\n"
        "     making object.\n",
        "'nonabsolute'\n     Lookup is performed only for files that are not "
        "absolute--\n"
        "     i.e. file names not beginning with the '/' character.\n",
        "'none'\n     No lookup is done for any files.",
        "'permissive'\n     The first file can be an absolute path, a path "
        "relative to '.',\n"
        "     or a path that can be looked up; all subsequent files must be\n"
        "     looked up. This is also known as "
        "first-absolute-or-lookup-with-dot.\n"}) {
    CHECK(stdout.find(description) != std::string::npos);
  }
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/option_guessing_is_disabled")
{
  auto const [rc, stdout, stderr] = run({"--supported-polic"});
  CHECK(rc == 1);
  CHECK(stdout == "");
  CHECK(stderr.find("Error processing command line in fhicl-get") !=
        std::string::npos);
}

TEST_CASE("fhicl-get-test/fhicl_get_test/missing_key")
{
  auto const [rc, stdout, stderr] =
    run({"--atom-as", "string", "fhicl-get-t.fcl"});
  CHECK(rc == 1);
  CHECK(stdout == "");
  CHECK(stderr.find(
          "A key must be specified unless the '--names-in' option is used.") !=
        std::string::npos);
}

TEST_CASE("fhicl-get-test/fhicl_get_test/retrieve_string")
{
  auto const [rc, stdout, stderr] =
    run({"--atom-as", "string", "a.billy", "fhicl-get-t.fcl"});
  CHECK(rc == 0);
  CHECK(stdout == "the kid\n");
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/retrieve_double")
{
  auto const [rc, stdout, stderr] =
    run({"--atom-as", "double", "c", "fhicl-get-t.fcl"});
  CHECK(rc == 0);
  CHECK(stdout == "1.25\n");
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/retrieve_int")
{
  auto const [rc, stdout, stderr] =
    run({"--atom-as", "int", "d", "fhicl-get-t.fcl"});
  CHECK(rc == 0);
  CHECK(stdout == "42\n");
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/retrieve_bool")
{
  auto const [rc, stdout, stderr] =
    run({"--atom-as", "bool", "e", "fhicl-get-t.fcl"});
  CHECK(rc == 0);
  CHECK(stdout == "0\n");
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/retrieve_sequence_int")
{
  auto const [rc, stdout, stderr] =
    run({"--sequence-of", "int", "f", "fhicl-get-t.fcl"});
  CHECK(rc == 0);
  CHECK(stdout == "1\n3\n");
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/unsupported_types")
{
  auto const [rc, stdout, stderr] =
    run({"--atom-as", "float", "e", "fhicl-get-t.fcl"});
  CHECK(rc == 1);
  CHECK(stdout == "");
  CHECK(stderr.find("The specified type 'float' is not supported") !=
        std::string::npos);
}

TEST_CASE("fhicl-get-test/fhicl_get_test/names_in_file")
{
  auto const [rc, stdout, stderr] = run({"--names-in", "fhicl-get-t.fcl"});
  CHECK(rc == 0);
  CHECK(stdout == "a\nb\nc\nd\ne\nf\n");
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/names_in_nonempty_table")
{
  auto const [rc, stdout, stderr] = run({"--names-in", "a", "fhicl-get-t.fcl"});
  CHECK(rc == 0);
  CHECK(stdout == "billy\n");
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/names_in_empty_table")
{
  auto const [rc, stdout, stderr] = run({"--names-in", "b", "fhicl-get-t.fcl"});
  CHECK(rc == 0);
  CHECK(stdout == "");
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/names_in_nonexistent_table_1")
{
  auto const [rc, stdout, stderr] =
    run({"--names-in", "g.h", "fhicl-get-t.fcl"});
  CHECK(rc == 1);
  CHECK(stdout == "");
  CHECK(stderr.find(
          "A parameter with the fully-qualified key 'g.h' does not exist.") !=
        std::string::npos);
}

TEST_CASE("fhicl-get-test/fhicl_get_test/names_in_nonexistent_table_2")
{
  auto const [rc, stdout, stderr] =
    run({"--names-in", "g.h", "--allow-missing", "fhicl-get-t.fcl"});
  CHECK(rc == 0);
  CHECK(stdout == "");
  CHECK(stderr == "");
}

TEST_CASE("fhicl-get-test/fhicl_get_test/names_in_nontable")
{
  auto const [rc, stdout, stderr] =
    run({"--names-in", "c", "--allow-missing", "fhicl-get-t.fcl"});
  CHECK(rc == 1);
  CHECK(stdout == "");
  CHECK(stderr.find("The parameter named 'c' does not have a table value.") !=
        std::string::npos);
}

TEST_CASE("fhicl-get-test/fhicl_get_main/const_argv_and_null_units")
{
  std::vector<char const*> args{
    "fhicl-get", "--atom-as", "int", "d", "fhicl-get-t.fcl"};
  redirect_streams sentry{};
  auto const rc =
    fhicl_get_main(static_cast<int>(args.size()), args.data(), nullptr);
  CHECK(rc == 0);
  CHECK(sentry.stdout() == "42\n");
  CHECK(sentry.stderr() == "");
}
