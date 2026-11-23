#ifndef fhiclcpp4_exception_h
#define fhiclcpp4_exception_h

// ======================================================================
//
// exception
//
// ======================================================================

#include <concepts>
#include <exception>
#include <list>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>

namespace fhicl4 {
  enum error {
    cant_find,
    cant_happen,
    cant_insert,
    number_is_too_large,
    parse_error,
    type_mismatch,
    protection_violation,
    cant_open_db,
    sql_error,
    unimplemented,
    other
  };

  class exception : public std::exception {
  public:
    using Category = std::string;
    using CategoryList = std::list<Category>;

    explicit exception(error code);
    exception(error code, std::string const& message);
    exception(error code, std::string const& message, exception const& cause);
    exception(exception const& other);

    constexpr error
    categoryCode() const
    {
      return code_;
    }
    constexpr int
    returnCode() const
    {
      return static_cast<int>(code_);
    }
    static std::string codeToString(error code);
    Category
    category() const
    {
      return categories_.front();
    }
    Category
    root_cause() const
    {
      return categories_.back();
    }
    CategoryList const&
    history() const
    {
      return categories_;
    }

    char const* what() const noexcept override;
    virtual std::string explain_self() const;

    template <class T>
    void
    append(T const& value)
    {
      message_ << value;
    }

    void
    append(std::ostream& (*manip)(std::ostream&))
    {
      manip(message_);
    }
    void
    append(std::ios_base& (*manip)(std::ios_base&))
    {
      manip(message_);
    }

  private:
    error code_;
    CategoryList categories_;
    std::ostringstream message_;
    mutable std::string what_;
  };

  std::ostream& operator<<(std::ostream&, exception const&);

  template <class E, class T>
    requires std::derived_from<std::remove_reference_t<E>, exception> &&
             (!std::is_const_v<std::remove_reference_t<E>>)
  E&&
  operator<<(E&& e, T const& value)
  {
    e.append(value);
    return std::forward<E>(e);
  }

  template <class E>
    requires std::derived_from<std::remove_reference_t<E>, exception> &&
             (!std::is_const_v<std::remove_reference_t<E>>)
  E&&
  operator<<(E&& e, std::ostream& (*manip)(std::ostream&))
  {
    e.append(manip);
    return std::forward<E>(e);
  }
}

// ======================================================================

#endif /* fhiclcpp4_exception_h */

// Local Variables:
// mode: c++
// End:
