#ifndef FHICLCPP4_TYPES_DETAIL_CONSTRUCTIONSCOPE_H
#define FHICLCPP4_TYPES_DETAIL_CONSTRUCTIONSCOPE_H

#include <cstddef>
#include <string>
#include <vector>

namespace fhicl4::detail {
  class ParameterBase;

  // A temporary bound by a delegating constructor spans its target's bases,
  // members and body, then restores the enclosing context on exit or unwind.
  class ConstructionScope {
  public:
    ConstructionScope() noexcept;
    ~ConstructionScope();
    ConstructionScope(ConstructionScope const&) = delete;
    ConstructionScope& operator=(ConstructionScope const&) = delete;

    static std::string bind_name(std::string const& name);
    static bool empty() noexcept;
    static std::string current();
    void close_name() noexcept;

    static void register_parameter(ParameterBase*);
    static void unregister_parameter(ParameterBase*) noexcept;
    static std::vector<ParameterBase*> take_members() noexcept;

  private:
    static ConstructionScope const* named_scope() noexcept;

    static thread_local ConstructionScope* active_;
    ConstructionScope* previous_;
    ConstructionScope* enclosing_table_{};
    std::size_t enclosing_size_{};
    int uncaught_on_entry_;
    std::string name_;
    bool collects_members_{};
    std::vector<ParameterBase*> members_;
  };
}

#endif // FHICLCPP4_TYPES_DETAIL_CONSTRUCTIONSCOPE_H
