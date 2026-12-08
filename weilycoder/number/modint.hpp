#ifndef MODINT_HPP
#define MODINT_HPP
#include "integer.hpp"
#include <cassert>
#include <cstdint>
#include <istream>
#include <ostream>
#include <streambuf>
#include <type_traits>
#include <utility>

// Montgomery arithmetic for the odd moduli of 32-bit and 64-bit width that stay below 2^(Bits - 1).
template <int Bits> class modint {
  static_assert(Bits == 32 || Bits == 64, "modint supports 32-bit and 64-bit values");

public:
  using value_type = typename detail::integer_types<Bits>::unsigned_type;
  using wide_value_type = typename detail::integer_types<Bits * 2>::unsigned_type;

  modint() : value_(0) {}

  template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0> modint(T value) : value_(encode(normalize(value))) {}

  // The modulus is shared by all values of this width and must be set before use.
  static void set_mod(std::uint64_t modulus) {
    assert(modulus > 1 && (modulus & 1) && modulus <= max_modulus());
    modulus_ = static_cast<value_type>(modulus);

    // Newton iteration: every round doubles the number of low bits in which `inverse` is correct.
    value_type inverse = 1;
    for (int width = 2; width <= Bits; width *= 2) inverse *= 2 - modulus_ * inverse;
    negative_inverse_ = static_cast<value_type>(0 - inverse);

    one_ = static_cast<value_type>((wide_value_type{1} << Bits) % modulus_); // one in Montgomery form
    r2_ = static_cast<value_type>(static_cast<wide_value_type>(one_) * one_ % modulus_);
  }

  static value_type mod() {
    assert(modulus_ != 0);
    return modulus_;
  }

  value_type value() const { return reduce(value_); }
  operator value_type() const { return value(); }

  modint &operator+=(modint rhs) {
    value_ += rhs.value_;
    if (value_ >= modulus_) value_ -= modulus_;
    return *this;
  }

  modint &operator-=(modint rhs) {
    value_ = value_ >= rhs.value_ ? value_ - rhs.value_ : value_ + modulus_ - rhs.value_;
    return *this;
  }

  modint &operator*=(modint rhs) {
    value_ = reduce(static_cast<wide_value_type>(value_) * rhs.value_);
    return *this;
  }

  modint &operator/=(modint rhs) { return *this *= rhs.inv(); }

  // `one_` is one in Montgomery form, which keeps increment, decrement and the power seed free of conversions.
  modint &operator++() { return *this += from_encoded(one_); }
  modint operator++(int) {
    modint previous = *this;
    ++*this;
    return previous;
  }

  modint &operator--() { return *this -= from_encoded(one_); }
  modint operator--(int) {
    modint previous = *this;
    --*this;
    return previous;
  }

  modint operator+() const { return *this; }
  modint operator-() const { return from_encoded(value_ == 0 ? 0 : modulus_ - value_); }

  modint pow(std::uint64_t exponent) const {
    modint result = from_encoded(one_);
    for (modint base = *this; exponent != 0; exponent >>= 1, base *= base) {
      if (exponent & 1) result *= base;
    }
    return result;
  }

  // Extended Euclid on the signed double width; only valid when the modulus and the value are coprime.
  modint inv() const {
    value_type old_remainder = modulus_, remainder = value();
    signed_wide_type old_coefficient = 0, coefficient = 1;
    while (remainder != 0) {
      const value_type quotient = old_remainder / remainder;
      old_remainder %= remainder;
      std::swap(old_remainder, remainder);
      old_coefficient -= static_cast<signed_wide_type>(quotient) * coefficient;
      std::swap(old_coefficient, coefficient);
    }
    assert(old_remainder == 1);
    old_coefficient %= modulus_;
    if (old_coefficient < 0) old_coefficient += modulus_;
    return modint(static_cast<value_type>(old_coefficient));
  }

  friend modint operator+(modint lhs, modint rhs) { return lhs += rhs; }
  friend modint operator-(modint lhs, modint rhs) { return lhs -= rhs; }
  friend modint operator*(modint lhs, modint rhs) { return lhs *= rhs; }
  friend modint operator/(modint lhs, modint rhs) { return lhs /= rhs; }
  friend bool operator==(modint lhs, modint rhs) { return lhs.value_ == rhs.value_; }
  friend bool operator!=(modint lhs, modint rhs) { return lhs.value_ != rhs.value_; }

private:
  using signed_wide_type = typename detail::integer_types<Bits * 2>::signed_type;

  static inline value_type modulus_ = 0;
  static inline value_type negative_inverse_ = 0;
  static inline value_type one_ = 0;
  static inline value_type r2_ = 0;

  value_type value_;

  // Twice the modulus stays below 2^Bits, which the reduction relies on.
  static constexpr std::uint64_t max_modulus() { return (std::uint64_t{1} << (Bits - 1)) - 1; }

  // Wraps an already encoded value instead of running it through the constructor.
  static modint from_encoded(value_type value) {
    modint result;
    result.value_ = value;
    return result;
  }

  // Returns value * 2^(-Bits) mod modulus_ for any value below modulus_ * 2^Bits.
  static value_type reduce(wide_value_type value) {
    assert(modulus_ != 0);
    const value_type factor = static_cast<value_type>(value) * negative_inverse_;
    value += static_cast<wide_value_type>(factor) * modulus_;
    value >>= Bits;
    const value_type result = static_cast<value_type>(value);
    return result >= modulus_ ? result - modulus_ : result;
  }

  static value_type encode(value_type value) { return reduce(static_cast<wide_value_type>(value) * r2_); }

  template <typename T> static value_type normalize(T value) {
    if constexpr (std::is_signed_v<T>) {
      // Negate inside the source width, so narrow types such as short and char keep their modulus of 2^width.
      using unsigned_type = std::make_unsigned_t<T>;
      const unsigned_type magnitude = static_cast<unsigned_type>(value < 0 ? unsigned_type{0} - static_cast<unsigned_type>(value) : value);
      const std::uint64_t remainder = magnitude % modulus_;
      return static_cast<value_type>(value < 0 && remainder != 0 ? modulus_ - remainder : remainder);
    } else {
      return static_cast<value_type>(value % modulus_);
    }
  }
};

using modint32 = modint<32>;
using modint64 = modint<64>;

// Accumulates the digits modulo the modulus straight from the stream buffer, so arbitrarily long tokens are accepted.
template <int Bits> std::istream &operator>>(std::istream &is, modint<Bits> &value) {
  using value_type = typename modint<Bits>::value_type;
  using wide_value_type = typename modint<Bits>::wide_value_type;
  const value_type modulus = modint<Bits>::mod();

  is >> std::ws;
  if (!is) return is;
  std::streambuf *const buffer = is.rdbuf();

  int character = buffer->sgetc();
  bool negative = false;
  if (character == '+' || character == '-') {
    negative = character == '-';
    character = buffer->snextc();
  }

  value_type remainder = 0;
  bool has_digit = false;
  while (character >= '0' && character <= '9') {
    remainder = static_cast<value_type>((static_cast<wide_value_type>(remainder) * 10 + static_cast<unsigned>(character - '0')) % modulus);
    has_digit = true;
    character = buffer->snextc();
  }

  if (character == std::char_traits<char>::eof()) is.setstate(std::ios::eofbit);
  if (!has_digit) {
    is.setstate(std::ios::failbit);
    return is;
  }
  value = negative && remainder != 0 ? static_cast<value_type>(modulus - remainder) : remainder;
  return is;
}

template <int Bits> std::ostream &operator<<(std::ostream &os, modint<Bits> value) { return os << value.value(); }
#endif // MODINT_HPP
