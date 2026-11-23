#include "fhiclcpp4/detail/canonical_value.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <limits>
#include <stdexcept>

namespace {
  constexpr std::string_view literal_chars{"\"'\\\n\t"};
  constexpr std::string_view escaped_chars{"\"'\\nt"};

  std::string
  to_decimal(std::string_view input, int base)
  {
    constexpr std::string_view lower{"0123456789abcdef"};
    constexpr std::string_view upper{"0123456789ABCDEF"};
    // Keep decimal digits in reverse order so carry digits can be appended.
    std::string digits{"0"};
    for (char const c : input) {
      auto pos = lower.find(c);
      if (pos == lower.npos)
        pos = upper.find(c);
      if (pos == upper.npos || pos >= static_cast<unsigned>(base))
        return {};

      int carry = static_cast<int>(pos);
      for (char& digit : digits) {
        carry += (digit - '0') * base;
        digit = static_cast<char>('0' + carry % 10);
        carry /= 10;
      }
      for (; carry != 0; carry /= 10)
        digits += static_cast<char>('0' + carry % 10);
    }
    std::ranges::reverse(digits);
    return digits;
  }

  std::string_view
  take_digits(std::string_view& input)
  {
    auto const first_other = input.find_first_not_of("0123456789");
    auto const digits = input.substr(0, first_other);
    input.remove_prefix(digits.size());
    return digits;
  }

  std::string
  escape(std::string_view input)
  {
    std::string result;
    for (char const c : input) {
      auto const pos = literal_chars.find(c);
      if (pos != literal_chars.npos) {
        result.append(1, '\\').append(1, escaped_chars[pos]);
      } else {
        if (!std::isprint(static_cast<unsigned char>(c)))
          throw std::invalid_argument{"unprintable character"};
        result += c;
      }
    }
    return result;
  }
}

bool
fhicl4::detail::canonical_number(std::string_view input, std::string& result)
try {
  if (input.empty())
    return false;
  if (input.starts_with('0') && input.size() > 2) {
    switch (input[1]) {
    case 'x':
    case 'X':
      return canonical_number(to_decimal(input.substr(2), 16), result);
    case 'b':
    case 'B':
      return canonical_number(to_decimal(input.substr(2), 2), result);
    }
  }

  bool const negative = input.front() == '-';
  if (negative || input.front() == '+')
    input.remove_prefix(1);

  auto const whole = take_digits(input);
  std::string_view fraction;
  if (input.starts_with('.')) {
    input.remove_prefix(1);
    fraction = take_digits(input);
  }
  if (whole.empty() && fraction.empty())
    return false;

  std::string_view exponent_text;
  if (!input.empty()) {
    if (!input.starts_with('e') && !input.starts_with('E'))
      return false;
    input.remove_prefix(1);
    exponent_text = input;
    if (input.starts_with('+') || input.starts_with('-'))
      input.remove_prefix(1);
    if (take_digits(input).empty() || !input.empty())
      return false;
  }

  std::string digits{whole};
  digits += fraction;
  auto const first = digits.find_first_not_of('0');
  if (first == digits.npos) {
    result += '0';
    return true;
  }
  auto const last = digits.find_last_not_of('0');
  digits = digits.substr(first, last - first + 1);

  // Match the previous int exponent conversion on the supported platforms,
  // without relying on atoi's undefined behavior for out-of-range input.
  int const exponent = exponent_text.empty() ?
                         0 :
                         static_cast<int>(std::strtol(
                           std::string{exponent_text}.c_str(), nullptr, 10));

  // Compute the point position relative to the first significant digit.
  auto const offset =
    static_cast<long long>(whole.size()) - static_cast<long long>(first);
  if ((exponent > 0 &&
       offset > std::numeric_limits<long long>::max() - exponent) ||
      offset <= std::numeric_limits<long long>::min() - std::min(exponent, 0))
    return false;
  auto const point_position = offset + exponent;
  if (negative)
    result += '-';
  if (point_position >= 1 && point_position <= 6 &&
      digits.size() <= static_cast<std::size_t>(point_position)) {
    result.append(digits).append(
      static_cast<std::size_t>(point_position) - digits.size(), '0');
  } else {
    if (digits.size() > 1)
      digits.insert(1, 1, '.');
    result += digits;
    if (point_position != 1)
      result.append(1, 'e').append(std::to_string(point_position - 1));
  }
  return true;
}
catch (...) {
  return false;
}

std::string
fhicl4::detail::unescape(std::string_view input)
{
  std::string result;
  for (std::size_t i = 0; i < input.size(); ++i) {
    char c = input[i];
    if (c == '\\' && i + 1 < input.size()) {
      c = input[++i];
      auto const pos = escaped_chars.find(c);
      if (pos == escaped_chars.npos)
        throw std::invalid_argument{std::string{"unknown escape: \\"} + c};
      c = literal_chars[pos];
    }
    result += c;
  }
  return result;
}

bool
fhicl4::detail::canonical_string(std::string_view input, std::string& result)
try {
  if (input.empty())
    return false;
  std::string value;
  if (input.size() >= 2 && input.front() == input.back()) {
    if (input.front() == '"') {
      value = unescape(input.substr(1, input.size() - 2));
      input = value;
    } else if (input.front() == '\'') {
      input = input.substr(1, input.size() - 2);
    }
  }
  result += '"' + escape(input) + '"';
  return true;
}
catch (...) {
  return false;
}
