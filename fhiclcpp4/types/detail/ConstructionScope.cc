#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/detail/printing_helpers.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/types/detail/ParameterBase.h"

#include <algorithm>
#include <cassert>
#include <exception>
#include <regex>
#include <utility>

namespace {
  std::regex const re_sequence_element{R"(\[\d+\])"};
}

namespace fhicl4::detail {
  constinit thread_local ConstructionScope* ConstructionScope::active_{};

  ConstructionScope::ConstructionScope() noexcept
    : previous_{std::exchange(active_, this)}
    , uncaught_on_entry_{std::uncaught_exceptions()}
  {
    for (auto* scope = previous_; scope; scope = scope->previous_) {
      if (scope->collects_members_) {
        enclosing_table_ = scope;
        enclosing_size_ = scope->members_.size();
        break;
      }
    }
  }

  ConstructionScope::~ConstructionScope()
  {
    if (enclosing_table_ && std::uncaught_exceptions() > uncaught_on_entry_) {
      assert(enclosing_table_->members_.size() >= enclosing_size_);
      enclosing_table_->members_.resize(enclosing_size_);
    }
    active_ = previous_;
  }

  ConstructionScope const*
  ConstructionScope::named_scope() noexcept
  {
    auto* scope = active_;
    while (scope && scope->name_.empty()) {
      scope = scope->previous_;
    }
    return scope;
  }

  std::string
  ConstructionScope::bind_name(std::string const& name)
  {
    if (name.empty()) {
      throw exception{error::other, "NameStackRegistry::full_key"}
        << "Cannot insert empty name into 'NameStackRegistry'.\n";
    }
    auto* scope = active_;
    assert(scope && scope->name_.empty());
    scope->name_ = empty() || std::regex_match(name, re_sequence_element) ?
                     name :
                     "." + name;
    auto key = scope->name_;
    while ((scope = scope->previous_)) {
      key.insert(0, scope->name_);
    }
    return key;
  }

  bool
  ConstructionScope::empty() noexcept
  {
    return !named_scope();
  }

  std::string
  ConstructionScope::current()
  {
    return named_scope()->name_;
  }

  void
  ConstructionScope::close_name() noexcept
  {
    name_.clear();
  }

  void
  ConstructionScope::register_parameter(ParameterBase* parameter)
  {
    assert(active_);
    if (auto* parent = active_->enclosing_table_;
        parent && is_table_member(parameter->key())) {
      parent->members_.push_back(parameter);
    }
    active_->collects_members_ = is_table(parameter->parameter_type());
  }

  void
  ConstructionScope::unregister_parameter(ParameterBase* parameter) noexcept
  {
    // A wrapper or fragment can fail after a registered subobject succeeded.
    // Leave slots in place so rollback can still use an enclosing checkpoint.
    for (auto* scope = active_; scope; scope = scope->previous_) {
      if (scope->collects_members_) {
        auto const member = std::ranges::find(scope->members_, parameter);
        if (member != scope->members_.end()) {
          *member = nullptr;
          break;
        }
      }
    }
  }

  std::vector<ParameterBase*>
  ConstructionScope::take_members() noexcept
  {
    assert(active_ && active_->collects_members_);
    active_->collects_members_ = false;
    std::erase(active_->members_, nullptr);
    return std::move(active_->members_);
  }
}
