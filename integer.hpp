#ifndef INTEGER_HPP
#define INTEGER_HPP
#include <algorithm>
#include <cstdint>
#include <istream>
#include <ostream>
#include <string>
#include <type_traits>

namespace detail {
template <int Bits> struct integer_types;

template <> struct integer_types<8> {
  using unsigned_type = std::uint8_t;
  using signed_type = std::int8_t;
};
template <> struct integer_types<16> {
  using unsigned_type = std::uint16_t;
  using signed_type = std::int16_t;
};
template <> struct integer_types<32> {
  using unsigned_type = std::uint32_t;
  using signed_type = std::int32_t;
};
template <> struct integer_types<64> {
  using unsigned_type = std::uint64_t;
  using signed_type = std::int64_t;
};
template <> struct integer_types<128> {
  using unsigned_type = __uint128_t;
  using signed_type = __int128_t;
};

template <typename Unsigned> bool parse_magnitude(const std::string &token, std::size_t index, Unsigned limit, Unsigned &parsed) {
  parsed = 0;
  for (; index < token.size(); ++index) {
    const char character = token[index];
    if (character < '0' || character > '9') return false;

    const Unsigned digit = static_cast<Unsigned>(character - '0');
    if (digit > limit || parsed > (limit - digit) / 10) return false;
    parsed = parsed * 10 + digit;
  }
  return true;
}

template <typename Unsigned> std::string to_decimal(Unsigned value) {
  std::string digits;
  do {
    digits.push_back(static_cast<char>('0' + static_cast<unsigned int>(value % 10)));
    value /= 10;
  } while (value != 0);
  std::reverse(digits.begin(), digits.end());
  return digits;
}

template <int Bits, bool IsSigned> class integer {
public:
  using value_type =
      typename std::conditional<IsSigned, typename integer_types<Bits>::signed_type, typename integer_types<Bits>::unsigned_type>::type;

  constexpr integer(value_type value = 0) : value_(value) {}

  template <int OtherBits> constexpr integer(const integer<OtherBits, IsSigned> &other) : value_(static_cast<value_type>(other)) {}

  constexpr operator value_type() const { return value_; }
  constexpr value_type value() const { return value_; }

  constexpr integer &operator+=(value_type rhs) { return value_ += rhs, *this; }
  constexpr integer &operator-=(value_type rhs) { return value_ -= rhs, *this; }
  constexpr integer &operator*=(value_type rhs) { return value_ *= rhs, *this; }
  constexpr integer &operator/=(value_type rhs) { return value_ /= rhs, *this; }
  constexpr integer &operator%=(value_type rhs) { return value_ %= rhs, *this; }
  constexpr integer &operator&=(value_type rhs) { return value_ &= rhs, *this; }
  constexpr integer &operator|=(value_type rhs) { return value_ |= rhs, *this; }
  constexpr integer &operator^=(value_type rhs) { return value_ ^= rhs, *this; }
  constexpr integer &operator<<=(int rhs) { return value_ <<= rhs, *this; }
  constexpr integer &operator>>=(int rhs) { return value_ >>= rhs, *this; }

  constexpr integer &operator++() { return ++value_, *this; }
  constexpr integer operator++(int) {
    integer previous = *this;
    return ++value_, previous;
  }
  constexpr integer &operator--() { return --value_, *this; }
  constexpr integer operator--(int) {
    integer previous = *this;
    return --value_, previous;
  }

private:
  value_type value_;
};
} // namespace detail

template <int Bits> using uint = detail::integer<Bits, false>;
template <int Bits> using sint = detail::integer<Bits, true>;

namespace detail {
template <int Bits, bool IsSigned> struct integer_io;

template <int Bits> struct integer_io<Bits, false> {
  using integer_type = integer<Bits, false>;
  using unsigned_type = typename integer_types<Bits>::unsigned_type;

  static bool read(const std::string &token, integer_type &value) {
    const bool negative = token[0] == '-';
    const std::size_t index = (token[0] == '+' || negative) ? 1 : 0;
    if (index == token.size()) return false;

    const unsigned_type limit = static_cast<unsigned_type>(~unsigned_type{0});
    unsigned_type parsed;
    if (!parse_magnitude(token, index, limit, parsed)) return false;
    if (negative) parsed = unsigned_type{0} - parsed;
    value = parsed;
    return true;
  }

  static std::string format(integer_type value) { return to_decimal(static_cast<unsigned_type>(value)); }
};

template <int Bits> struct integer_io<Bits, true> {
  using integer_type = integer<Bits, true>;
  using value_type = typename integer_type::value_type;
  using unsigned_type = typename integer_types<Bits>::unsigned_type;

  static bool read(const std::string &token, integer_type &value) {
    const bool negative = token[0] == '-';
    const std::size_t index = (token[0] == '+' || negative) ? 1 : 0;
    if (index == token.size()) return false;

    constexpr unsigned_type sign_bit = unsigned_type{1} << (Bits - 1);
    const unsigned_type limit = negative ? sign_bit : sign_bit - 1;
    unsigned_type parsed;
    if (!parse_magnitude(token, index, limit, parsed)) return false;

    value_type parsed_value;
    if (negative && parsed != 0) parsed_value = -static_cast<value_type>(parsed - 1) - 1;
    else parsed_value = static_cast<value_type>(parsed);
    value = parsed_value;
    return true;
  }

  static std::string format(integer_type value) {
    const value_type number = value.value();
    const bool negative = number < 0;
    unsigned_type magnitude = static_cast<unsigned_type>(number);
    if (negative) magnitude = unsigned_type{0} - magnitude;

    std::string result = to_decimal(magnitude);
    if (negative) result.insert(result.begin(), '-');
    return result;
  }
};
} // namespace detail

template <int Bits, bool IsSigned> std::istream &operator>>(std::istream &is, detail::integer<Bits, IsSigned> &value) {
  std::string token;
  if (!(is >> token)) return is;

  if (!detail::integer_io<Bits, IsSigned>::read(token, value)) { is.setstate(std::ios::failbit); }
  return is;
}

template <int Bits, bool IsSigned> std::ostream &operator<<(std::ostream &os, detail::integer<Bits, IsSigned> value) {
  return os << detail::integer_io<Bits, IsSigned>::format(value);
}
#endif // INTEGER_HPP
