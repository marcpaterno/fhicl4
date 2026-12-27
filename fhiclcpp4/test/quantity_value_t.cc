#include "fhiclcpp4/DatabaseSupport.h"
#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/ParameterSetRegistry.h"
#include "fhiclcpp4/ParameterSetWalker.h"
#include "fhiclcpp4/detail/print_mode.h"
#include "fhiclcpp4/detail/printing_helpers.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/extended_value.h"
#include "fhiclcpp4/intermediate_table.h"
#include "fhiclcpp4/test/test_quantity_types.h"
#include "fhiclcpp4/unit_system.h"
#include "fhiclcpp4/value_codec.h"

#ifdef FHICL4_TEST_HAS_HIDDEN_DSO
#include "fhiclcpp4/test/quantity_hidden_dso.h"
#endif

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_predicate.hpp>

#include <array>
#include <complex>
#include <cstdint>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using namespace fhicl4;
using namespace fhicl4_test;

namespace {

  auto
  is_type_mismatch()
  {
    return Catch::Matchers::Predicate<fhicl4::exception>(
      [](auto const& e) { return e.categoryCode() == type_mismatch; });
  }

  auto
  is_cant_insert()
  {
    return Catch::Matchers::Predicate<fhicl4::exception>(
      [](auto const& e) { return e.categoryCode() == cant_insert; });
  }

  unit_system
  make_catalog(bool prefer_gev = false)
  {
    unit_system sys;
    dimension_vec const energy_dim{{{"g", 1}, {"m", 2}, {"s", -2}}};
    dimension_vec const voltage_dim{{{"g", 1}, {"m", 2}, {"s", -3}, {"A", -1}}};
    dimension_vec const xs_dim = dimension_vec::base("kind_cross_section");

    sys.register_base_dimension("m", "mm", {1.0, -3});
    sys.register_base_dimension("s", "ns", {1.0, -9});
    sys.register_base_dimension("g", "g", {1.0, 0});
    sys.register_base_dimension("A", "A", {1.0, 0});
    sys.register_base_dimension("ADC", "ADC", {1.0, 0});
    sys.register_base_dimension("kind_cross_section", "nb", {1.0, -37});

    sys.register_preferred_unit("mm", {1.0, -3}, dimension_vec::base("m"));
    sys.register_preferred_unit("ns", {1.0, -9}, dimension_vec::base("s"));
    sys.register_preferred_unit("nb", {1.0, -37}, xs_dim);
    sys.register_preferred_unit("V", {1.0, 3}, voltage_dim);
    if (prefer_gev) {
      sys.register_preferred_unit("GeV", {1.602176634, -7}, energy_dim);
    } else {
      sys.register_preferred_unit("MeV", {1.602176634, -10}, energy_dim);
    }

    sys.register_unit("m", {1.0, 0}, dimension_vec::base("m"));
    sys.register_unit("cm", {1.0, -2}, dimension_vec::base("m"));
    sys.register_unit("mm", {1.0, -3}, dimension_vec::base("m"));
    sys.register_unit("in", {2.54, -2}, dimension_vec::base("m"));
    sys.register_unit("ns", {1.0, -9}, dimension_vec::base("s"));
    sys.register_unit("keV", {1.602176634, -13}, energy_dim);
    sys.register_unit("MeV", {1.602176634, -10}, energy_dim);
    sys.register_unit("GeV", {1.602176634, -7}, energy_dim);
    sys.register_unit("nb", {1.0, -37}, xs_dim);
    sys.register_unit("pb", {1.0, -40}, xs_dim);
    sys.register_unit("mV", {1.0, 0}, voltage_dim);
    sys.register_unit("V", {1.0, 3}, voltage_dim);
    sys.register_unit("ADC", {1.0, 0}, dimension_vec::base("ADC"));
    return sys;
  }

  class RecordingWalker final : public ParameterSetWalker {
  public:
    std::vector<std::pair<std::string, std::string>> atoms;

  private:
    void
    enter_table(key_t const&, any_t const&) override
    {}
    void
    enter_sequence(key_t const&, any_t const&) override
    {}
    void
    atom(key_t const& k, any_t const& a) override
    {
      atoms.emplace_back(k, detail::atom::value(a));
    }
  };

} // namespace

TEST_CASE("extended_value QUANTITY tag and intermediate_table round-trip")
{
  auto const sys = make_catalog();
  auto const kev = *sys.lookup("keV");
  auto const qv =
    sys.make_quantity(scaled_number{500.0, 0} * kev.scale, kev.dim);

  extended_value xv{false, QUANTITY, detail::encode(qv), "test.fcl:12"};
  CHECK(xv.is_a(QUANTITY));
  CHECK(xv.to_string() == "0.5 MeV");
  CHECK(quantity_value(xv) == qv);
  CHECK_THROWS_AS(extended_value::atom_t(xv), std::bad_any_cast);

  xv.set_prolog(true);
  CHECK(xv.to_string().empty());
  xv.set_prolog(false);
  CHECK(xv.to_string() == "0.5 MeV");

  intermediate_table tbl;
  CHECK(tbl.put("threshold", qv));
  CHECK(tbl.put("length", TestLength{81.2}));
  CHECK(
    tbl.put("seq", std::vector<TestLength>{TestLength{1.0}, TestLength{2.5}}));
  CHECK(tbl.find("threshold").is_a(QUANTITY));
  CHECK(tbl.find("length").is_a(QUANTITY));
  CHECK(tbl.get<quantity_value>("threshold") == qv);
  CHECK(tbl.get<TestEnergy>("threshold") == TestEnergy{0.5});
  CHECK(tbl.get<TestLength>("length") == TestLength{81.2});
  CHECK_THROWS_MATCHES(
    tbl.get<double>("threshold"), fhicl4::exception, is_type_mismatch());

  auto const ps = ParameterSet::make(tbl);
  CHECK(ps.is_key_to_atom("threshold"));
  CHECK(ps.is_key_to_atom("length"));
  CHECK(ps.is_key_to_sequence("seq"));
  CHECK(ps.get<TestEnergy>("threshold") == TestEnergy{0.5});
  CHECK(ps.get<TestLength>("length") == TestLength{81.2});
  CHECK(ps.get<std::vector<TestLength>>("seq") ==
        std::vector<TestLength>{TestLength{1.0}, TestLength{2.5}});
}

TEST_CASE("Canonical quantity serialization produces identical ParameterSetIDs "
          "across print modes, walker, registry, and DatabaseSupport")
{
  auto const sys = make_catalog(false);
  auto const mm = *sys.lookup("mm");
  auto const cm = *sys.lookup("cm");
  auto const inch = *sys.lookup("in");
  auto const kev = *sys.lookup("keV");
  auto const mev = *sys.lookup("MeV");
  auto const pb = *sys.lookup("pb");
  auto const nb = *sys.lookup("nb");

  // Two physically equivalent ways of expressing the exact same parameters.
  auto const len_sum = sys.make_quantity((scaled_number{5.0, 0} * mm.scale) +
                                           (scaled_number{3.0, 0} * inch.scale),
                                         mm.dim);
  auto const len_cm =
    sys.make_quantity(scaled_number{8.12, 0} * cm.scale, cm.dim);
  auto const energy_kev =
    sys.make_quantity(scaled_number{500.0, 0} * kev.scale, kev.dim);
  auto const energy_mev =
    sys.make_quantity(scaled_number{0.5, 0} * mev.scale, mev.dim);
  auto const xs_pb =
    sys.make_quantity(scaled_number{6500.0, 0} * pb.scale, pb.dim);
  auto const xs_nb =
    sys.make_quantity(scaled_number{6.5, 0} * nb.scale, nb.dim);

  auto make_ps = [](quantity_value const& e,
                    quantity_value const& l,
                    quantity_value const& s) {
    intermediate_table tbl;
    tbl.insert("e",
               extended_value{false, QUANTITY, detail::encode(e), "a.fcl:1"});
    tbl.insert("l",
               extended_value{false, QUANTITY, detail::encode(l), "a.fcl:2"});
    tbl.insert("sub.s",
               extended_value{false, QUANTITY, detail::encode(s), "a.fcl:3"});
    return ParameterSet::make(tbl);
  };

  auto const ps1 = make_ps(energy_kev, len_sum, xs_pb);
  auto const ps2 = make_ps(energy_mev, len_cm, xs_nb);

  CHECK(ps1.to_string() == "e:0.5 MeV l:81.2 mm sub:{s:6.5 nb}");
  CHECK(ps1.to_string() == ps2.to_string());
  CHECK(ps1.to_compact_string() == ps2.to_compact_string());
  CHECK(ps1.to_indented_string(0, detail::print_mode::raw) ==
        ps2.to_indented_string(0, detail::print_mode::raw));
  CHECK(ps1.to_indented_string(0, detail::print_mode::annotated) ==
        ps2.to_indented_string(0, detail::print_mode::annotated));
  CHECK(ps1.to_indented_string(0, detail::print_mode::prefix_annotated) ==
        ps2.to_indented_string(0, detail::print_mode::prefix_annotated));
  CHECK(ps1.id() == ps2.id());
  CHECK(ps1 == ps2);

  // Check exact formatting of all three indented print modes.
  CHECK(ps1.to_indented_string(0, detail::print_mode::raw) == "e: 0.5 MeV\n"
                                                              "l: 81.2 mm\n"
                                                              "sub: {\n"
                                                              "   s: 6.5 nb\n"
                                                              "}\n");
  CHECK(ps1.to_indented_string(0, detail::print_mode::annotated)
          .contains("e: 0.5 MeV  # a.fcl:1"));
  CHECK(ps1.to_indented_string(0, detail::print_mode::prefix_annotated)
          .contains("#KEY|e|\n#SRC|a.fcl:1|\ne: 0.5 MeV\n"));

  // Different preferred catalog produces a different canonical string and ID.
  auto const gev_sys = make_catalog(true);
  auto const energy_gev =
    gev_sys.make_quantity(scaled_number{500.0, 0} * kev.scale, kev.dim);
  auto const ps_gev = make_ps(energy_gev, len_cm, xs_nb);
  CHECK(ps_gev.to_string() == "e:0.0005 GeV l:81.2 mm sub:{s:6.5 nb}");
  CHECK(ps_gev.id() != ps1.id());

  // ParameterSetWalker sees canonical atom representations.
  RecordingWalker walker;
  ps1.walk(walker);
  REQUIRE(walker.atoms.size() == 3);
  CHECK(walker.atoms[0] == std::pair<std::string, std::string>{"e", "0.5 MeV"});
  CHECK(walker.atoms[1] == std::pair<std::string, std::string>{"l", "81.2 mm"});
  CHECK(walker.atoms[2] == std::pair<std::string, std::string>{"s", "6.5 nb"});

  // ParameterSetRegistry deduplicates equivalent ParameterSets.
  auto const id1 = ParameterSetRegistry::put(ps1);
  auto const id2 = ParameterSetRegistry::put(ps2);
  CHECK(id1 == id2);
  CHECK(ParameterSetRegistry::has(id1));
  CHECK(ParameterSetRegistry::get(id1).get<TestEnergy>("e") == TestEnergy{0.5});

  // DatabaseSupport serializes canonical quantity strings and XXH3-128 hashes.
  std::vector<std::string> records1;
  std::vector<std::string> hashes1;
  decompose_parameterset(ps1, records1, hashes1);

  std::vector<std::string> records2;
  std::vector<std::string> hashes2;
  decompose_parameterset(ps2, records2, hashes2);

  REQUIRE(records1.size() == 2);
  CHECK(records1 == records2);
  CHECK(hashes1 == hashes2);
  CHECK(records1[0] == ps1.to_compact_string());
  CHECK(records1[1] == "s:6.5 nb");
  CHECK(hashes1[0] == ps1.id().to_string());
}

TEST_CASE("ParameterSet put, put_or_replace, put_or_replace_compatible, get, "
          "and get_if_present work with value_codec<T>")
{
  ParameterSet ps;
  ps.put("len", TestLength{5.4});
  CHECK(ps.to_string() == "len:5.4 mm");
  CHECK(ps.get<TestLength>("len") == TestLength{5.4});

  auto const maybe_len = ps.get_if_present<TestLength>("len");
  REQUIRE(maybe_len.has_value());
  CHECK(*maybe_len == TestLength{5.4});
  CHECK_FALSE(ps.get_if_present<TestLength>("missing").has_value());

  TestLength out_len{};
  CHECK(ps.get_if_present("len", out_len));
  CHECK(out_len == TestLength{5.4});

  CHECK_THROWS_MATCHES(
    ps.put("len", TestLength{1.0}), fhicl4::exception, is_cant_insert());

  ps.put_or_replace("len", TestLength{10.0});
  CHECK(ps.get<TestLength>("len") == TestLength{10.0});

  // put_or_replace_compatible: nil -> quantity, atom -> quantity, quantity ->
  // quantity.
  ps.put("opt");
  CHECK_NOTHROW(ps.put_or_replace_compatible("opt", TestTime{7.0}));
  CHECK(ps.get<TestTime>("opt") == TestTime{7.0});
  CHECK_NOTHROW(ps.put_or_replace_compatible("opt", TestTime{9.5}));
  CHECK(ps.get<TestTime>("opt") == TestTime{9.5});

  // Incompatible replacements fail with cant_insert.
  ps.put("seq", std::vector<TestLength>{TestLength{1.0}, TestLength{2.0}});
  ParameterSet sub;
  sub.put("t", TestTime{3.0});
  ps.put("tbl", sub);

  CHECK_THROWS_MATCHES(ps.put_or_replace_compatible("seq", TestLength{1.0}),
                       fhicl4::exception,
                       is_cant_insert());
  CHECK_THROWS_MATCHES(ps.put_or_replace_compatible("tbl", TestLength{1.0}),
                       fhicl4::exception,
                       is_cant_insert());
  CHECK_THROWS_MATCHES(
    ps.put_or_replace_compatible("opt", std::vector<TestTime>{TestTime{1.0}}),
    fhicl4::exception,
    is_cant_insert());
  CHECK_THROWS_MATCHES(ps.put_or_replace_compatible("opt", sub),
                       fhicl4::exception,
                       is_cant_insert());

  // Sequence, array, pair, and tuple round-trip.
  CHECK(ps.get<std::vector<TestLength>>("seq") ==
        std::vector<TestLength>{TestLength{1.0}, TestLength{2.0}});
  ps.put("arr", std::array<TestLength, 2>{TestLength{3.0}, TestLength{4.0}});
  CHECK(ps.get<std::array<TestLength, 2>>("arr") ==
        std::array<TestLength, 2>{TestLength{3.0}, TestLength{4.0}});
  ps.put("pr", std::pair{TestLength{5.0}, TestTime{6.0}});
  CHECK((ps.get<std::pair<TestLength, TestTime>>("pr") ==
         std::pair{TestLength{5.0}, TestTime{6.0}}));
  ps.put("tup", std::tuple{TestLength{1.0}, 42, TestTime{2.0}});
  CHECK((ps.get<std::tuple<TestLength, int, TestTime>>("tup") ==
         std::tuple{TestLength{1.0}, 42, TestTime{2.0}}));
}

TEST_CASE("Strict type-mismatch and bare-zero decoding rules")
{
  ParameterSet ps = ParameterSet::make(R"(
    z_int: 0
    z_real: 0.0
    z_neg: -0
    z_exp: 0e0
    nonzero_int: 7
    nonzero_real: 3.14
    str_zero: "0"
    str_qty: "5 mm"
    b_false: false
    b_true: true
    nil_val: @nil
    cmplx_zero: (0, 0)
    seq_zero: [0]
    tbl_empty: {}
  )");
  ps.put("put_z_int", 0);
  ps.put("put_z_dbl", 0.0);
  ps.put("len", TestLength{5.4});
  ps.put("time", TestTime{7.0});
  ps.put("zero_time", TestTime{0.0});

  // Decoding untyped primitives from a stored quantity must throw
  // type_mismatch.
  CHECK_THROWS_MATCHES(
    ps.get<double>("len"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    ps.get<float>("len"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    ps.get<int>("len"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    ps.get<unsigned>("len"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    ps.get<std::int64_t>("len"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    ps.get<bool>("len"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    ps.get<std::string>("len"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    ps.get<std::nullptr_t>("len"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    ps.get<std::complex<double>>("len"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    ps.get<ParameterSet>("len"), fhicl4::exception, is_type_mismatch());

  // Bare zero is accepted by typed quantities.
  for (auto const* key :
       {"z_int", "z_real", "z_neg", "z_exp", "put_z_int", "put_z_dbl"}) {
    CAPTURE(key);
    CHECK(ps.get<TestLength>(key) == TestLength{0.0});
    CHECK(ps.get<TestTime>(key) == TestTime{0.0});
    CHECK(ps.get<TestEnergy>(key) == TestEnergy{0.0});
  }

  // Non-zero bare numbers, strings, bools, @nil, complex, sequences, tables,
  // and wrong-dimension quantities (even zero of the wrong dimension!) fail.
  for (auto const* bad_key : {"nonzero_int",
                              "nonzero_real",
                              "str_zero",
                              "str_qty",
                              "b_false",
                              "b_true",
                              "nil_val",
                              "cmplx_zero",
                              "seq_zero",
                              "tbl_empty",
                              "time",
                              "zero_time"}) {
    CAPTURE(bad_key);
    CHECK_THROWS_MATCHES(
      ps.get<TestLength>(bad_key), fhicl4::exception, is_type_mismatch());
  }

  // Verify as_bare_number / is_bare_zero / describe_value directly.
  CHECK(is_bare_zero(detail::encode(0)));
  CHECK(is_bare_zero(detail::encode(0.0)));
  CHECK_FALSE(is_bare_zero(detail::encode("0")));
  CHECK_FALSE(is_bare_zero(detail::encode(7)));
  CHECK_FALSE(is_bare_zero(detail::encode(nullptr)));
  CHECK_FALSE(is_bare_zero(detail::encode(TestLength{0.0})));

  CHECK(as_bare_number(detail::encode(42)) == 42.0);
  CHECK(as_bare_number(detail::encode(0.0)) == 0.0);
  CHECK_FALSE(as_bare_number(detail::encode("42")).has_value());
  CHECK_FALSE(as_bare_number(detail::encode(true)).has_value());
  CHECK_FALSE(as_bare_number(detail::encode(nullptr)).has_value());
  CHECK_FALSE(as_bare_number(detail::encode(TestLength{5.0})).has_value());
}

#ifdef FHICL4_TEST_HAS_HIDDEN_DSO
TEST_CASE("Out-of-band quantity_value works across -fvisibility=hidden DSO "
          "boundaries (ADR 0005)")
{
  auto const sys = make_catalog();

  // Hidden DSO constructs ParameterSet -> main executable reads and serializes.
  auto const hidden_ps = make_hidden_visibility_pset(sys);
  CHECK(hidden_ps.get<TestEnergy>("threshold") == TestEnergy{0.5});
  CHECK(hidden_ps.get<TestLength>("length") == TestLength{81.2});
  CHECK(hidden_ps.get<TestTime>("direct_time") == TestTime{12.5});
  CHECK(hidden_ps.get<std::vector<TestLength>>("lengths") ==
        std::vector<TestLength>{TestLength{1.0}, TestLength{2.5}});
  CHECK(hidden_ps.to_string() == "direct_time:12.5 ns length:81.2 mm "
                                 "lengths:[1 mm,2.5 mm] threshold:0.5 MeV");
  CHECK_THROWS_MATCHES(
    hidden_ps.get<double>("length"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(
    hidden_ps.get<int>("length"), fhicl4::exception, is_type_mismatch());
  CHECK_THROWS_MATCHES(hidden_ps.get<std::string>("length"),
                       fhicl4::exception,
                       is_type_mismatch());
  CHECK_THROWS_MATCHES(
    hidden_ps.get<TestTime>("length"), fhicl4::exception, is_type_mismatch());

  // Main executable constructs ParameterSet -> hidden DSO decodes, walks,
  // and enforces type_mismatch across the -fvisibility=hidden boundary.
  ParameterSet local_ps = ParameterSet::make(R"(
    bare_zero: 0
    bare_nonzero: 7
    str_val: "5 mm"
    nil_val: @nil
  )");
  local_ps.put("pitch", TestLength{5.4});
  local_ps.put("gate", TestTime{9.0});
  CHECK(read_hidden_visibility_length(local_ps, "pitch") == TestLength{5.4});
  CHECK(read_hidden_visibility_length(local_ps, "bare_zero") ==
        TestLength{0.0});
  CHECK(walk_hidden_visibility_quantity_text(local_ps, "pitch") == "5.4 mm");

  CHECK_THROWS_MATCHES(read_hidden_visibility_double(local_ps, "pitch"),
                       fhicl4::exception,
                       is_type_mismatch());
  for (auto const* bad_key : {"gate", "bare_nonzero", "str_val", "nil_val"}) {
    CAPTURE(bad_key);
    CHECK_THROWS_MATCHES(read_hidden_visibility_length(local_ps, bad_key),
                         fhicl4::exception,
                         is_type_mismatch());
  }
}
#endif
