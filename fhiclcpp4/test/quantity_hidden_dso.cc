#include "fhiclcpp4/test/quantity_hidden_dso.h"

#include "fhiclcpp4/ParameterSetWalker.h"
#include "fhiclcpp4/intermediate_table.h"
#include "fhiclcpp4/value_codec.h"

namespace fhicl4_test {

  namespace {
    class QuantityTextFinder final : public fhicl4::ParameterSetWalker {
    public:
      explicit QuantityTextFinder(std::string target)
        : target_{std::move(target)}
      {}

      std::string const&
      found() const noexcept
      {
        return found_;
      }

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
        if (k == target_) {
          if (auto const* q = fhicl4::as_quantity(a)) {
            found_ = q->canonical_text;
          }
        }
      }

      std::string target_;
      std::string found_;
    };
  } // namespace

  fhicl4::ParameterSet
  make_hidden_visibility_pset(fhicl4::unit_system const& sys)
  {
    fhicl4::intermediate_table tbl;
    auto const kev = *sys.lookup("keV");
    auto const energy_qv =
      sys.make_quantity(fhicl4::scaled_number{500.0, 0} * kev.scale, kev.dim);
    tbl.put("threshold", energy_qv);
    tbl.put("length", TestLength{81.2});
    auto ps = fhicl4::ParameterSet::make(tbl);
    ps.put("direct_time", TestTime{7.0});
    ps.put_or_replace("length", TestLength{81.2});
    ps.put_or_replace_compatible("direct_time", TestTime{12.5});
    ps.put("lengths",
           std::vector<TestLength>{TestLength{1.0}, TestLength{2.5}});
    return ps;
  }

  TestLength
  read_hidden_visibility_length(fhicl4::ParameterSet const& ps,
                                std::string const& key)
  {
    return ps.get<TestLength>(key);
  }

  double
  read_hidden_visibility_double(fhicl4::ParameterSet const& ps,
                                std::string const& key)
  {
    return ps.get<double>(key);
  }

  std::string
  walk_hidden_visibility_quantity_text(fhicl4::ParameterSet const& ps,
                                       std::string const& target_key)
  {
    QuantityTextFinder finder{target_key};
    ps.walk(finder);
    return finder.found();
  }

} // namespace fhicl4_test
