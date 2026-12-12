#ifndef WEILYCODER_NUMBER_INTEGER_HPP
#define WEILYCODER_NUMBER_INTEGER_HPP
#include <cstdint>
#include <istream>
#include <ostream>
#include <streambuf>
#include <string_view>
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

// Thin wrapper that keeps a fixed-width integer a distinct type, so stream operators can be provided for every width.
template <int Bits, bool IsSigned> class integer {
public:
  using value_type = std::conditional_t<IsSigned, typename integer_types<Bits>::signed_type, typename integer_types<Bits>::unsigned_type>;

  constexpr integer(value_type value = 0) : value_(value) {}
  template <int OtherBits> constexpr integer(integer<OtherBits, IsSigned> other) : value_(static_cast<value_type>(other)) {}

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
  constexpr integer operator++(int) { return integer(value_++); }
  constexpr integer &operator--() { return --value_, *this; }
  constexpr integer operator--(int) { return integer(value_--); }

private:
  value_type value_;
};
} // namespace detail

template <int Bits> using uintn = detail::integer<Bits, false>;
template <int Bits> using sintn = detail::integer<Bits, true>;

// Reads an optional sign followed by decimal digits straight from the stream buffer, so no token string is built, and an
// out-of-range value sets failbit instead of silently wrapping.
template <int Bits, bool IsSigned> std::istream &operator>>(std::istream &is, detail::integer<Bits, IsSigned> &value) {
  using unsigned_type = typename detail::integer_types<Bits>::unsigned_type;
  using value_type = typename detail::integer<Bits, IsSigned>::value_type;

  is >> std::ws;
  if (!is) return is;
  std::streambuf *const buffer = is.rdbuf();

  int character = buffer->sgetc();
  bool negative = false;
  if (character == '+' || character == '-') {
    negative = character == '-';
    character = buffer->snextc();
  }

  // A signed magnitude may use the sign bit, so 2^(Bits - 1) is still accepted while parsing and rejected afterwards.
  constexpr unsigned_type limit =
      IsSigned ? static_cast<unsigned_type>(unsigned_type{1} << (Bits - 1)) : static_cast<unsigned_type>(~unsigned_type{0});
  const unsigned_type quotient = static_cast<unsigned_type>(limit / 10);
  const unsigned_type last_digit = static_cast<unsigned_type>(limit % 10);

  unsigned_type magnitude = 0;
  bool has_digit = false;
  while (character >= '0' && character <= '9') {
    const unsigned_type digit = static_cast<unsigned_type>(character - '0');
    if (magnitude > quotient || (magnitude == quotient && digit > last_digit)) {
      is.setstate(std::ios::failbit);
      return is;
    }
    magnitude = static_cast<unsigned_type>(magnitude * 10 + digit);
    has_digit = true;
    character = buffer->snextc();
  }

  if (character == std::char_traits<char>::eof()) is.setstate(std::ios::eofbit);
  if (!has_digit || (IsSigned && !negative && magnitude == limit)) {
    is.setstate(std::ios::failbit);
    return is;
  }

  if constexpr (IsSigned) {
    if (negative && magnitude != 0) value = static_cast<value_type>(-static_cast<value_type>(magnitude - 1) - 1);
    else value = static_cast<value_type>(magnitude);
  } else {
    value = static_cast<value_type>(negative ? unsigned_type{0} - magnitude : magnitude);
  }
  return is;
}

// Writes the decimal digits from a stack buffer, so the value is inserted as one view instead of a heap allocated string.
template <int Bits, bool IsSigned> std::ostream &operator<<(std::ostream &os, detail::integer<Bits, IsSigned> value) {
  using unsigned_type = typename detail::integer_types<Bits>::unsigned_type;

  unsigned_type magnitude = static_cast<unsigned_type>(value.value());
  bool negative = false;
  if constexpr (IsSigned) {
    negative = value.value() < 0;
    if (negative) magnitude = static_cast<unsigned_type>(unsigned_type{0} - magnitude);
  }

  char buffer[3 * sizeof(unsigned_type) + 2]; // enough for every digit of the widest value plus a sign
  char *const end = buffer + sizeof buffer;
  char *begin = end;
  do {
    *--begin = static_cast<char>('0' + static_cast<unsigned>(magnitude % 10));
    magnitude = static_cast<unsigned_type>(magnitude / 10);
  } while (magnitude != 0);
  if (negative) *--begin = '-';
  return os << std::string_view(begin, static_cast<std::size_t>(end - begin));
}
#endif // WEILYCODER_NUMBER_INTEGER_HPP
