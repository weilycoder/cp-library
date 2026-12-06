#ifndef MODINT_HPP
#define MODINT_HPP
#include "integer.hpp"
#include <cassert>
#include <cstdint>
#include <istream>
#include <ostream>
#include <string>
#include <type_traits>

template <int Bits> class modint {
  static_assert(Bits == 32 || Bits == 64, "modint supports 32-bit and 64-bit values");

public:
  using integer_type = uint<Bits>;
  using wide_type = uint<Bits * 2>;
  using signed_wide_type = sint<Bits * 2>;
  using value_type = typename integer_type::value_type;
  using wide_value_type = typename wide_type::value_type;
  using signed_wide_value_type = typename signed_wide_type::value_type;

  modint() : value_(encode(0)) {}

  template <typename T, typename std::enable_if<std::is_integral<T>::value, int>::type = 0>
  modint(T value) : value_(encode(normalize(value))) {}

  // The modulus is shared by all values of this width and must be set before use.
  static void set_mod(std::uint64_t modulus) {
    assert(modulus > 1 && (modulus & 1));
    assert(modulus <= max_modulus());

    context &ctx = state();
    ctx.modulus = static_cast<value_type>(modulus);
    value_type inverse = 1;
    for (int i = 0; i < (Bits == 32 ? 5 : 6); ++i) inverse *= 2 - inverse * modulus;
    ctx.negative_inverse = value_type{0} - inverse;

    const wide_value_type radix = wide_value_type{1} << Bits;
    const value_type radix_mod = static_cast<value_type>(radix % modulus);
    ctx.r2 = static_cast<value_type>((wide_value_type(radix_mod) * radix_mod) % modulus);
  }

  static value_type mod() {
    assert(state().modulus != 0);
    return state().modulus.value();
  }

  value_type value() const { return reduce(static_cast<wide_value_type>(value_.value())); }
  operator value_type() const { return value(); }

  modint &operator+=(modint rhs) {
    value_type sum = value_.value() + rhs.value_.value();
    if (sum >= mod()) sum -= mod();
    value_ = sum;
    return *this;
  }

  modint &operator-=(modint rhs) {
    const value_type modulus = mod();
    const value_type lhs = value_.value();
    const value_type right = rhs.value_.value();
    value_ = lhs < right ? lhs + modulus - right : lhs - right;
    return *this;
  }

  modint &operator*=(modint rhs) {
    value_ = reduce(static_cast<wide_value_type>(value_.value()) * rhs.value_.value());
    return *this;
  }

  modint &operator/=(modint rhs) { return *this *= rhs.inv(); }

  modint &operator++() { return *this += modint(1); }
  modint operator++(int) {
    modint previous = *this;
    ++*this;
    return previous;
  }
  modint &operator--() { return *this -= modint(1); }
  modint operator--(int) {
    modint previous = *this;
    --*this;
    return previous;
  }

  modint operator+() const { return *this; }
  modint operator-() const {
    modint result;
    result.value_ = value_.value() == 0 ? 0 : mod() - value_.value();
    return result;
  }

  modint pow(std::uint64_t exponent) const {
    modint base = *this;
    modint result(1);
    while (exponent != 0) {
      if (exponent & 1) result *= base;
      base *= base;
      exponent >>= 1;
    }
    return result;
  }

  modint inv() const {
    const value_type modulus = mod();
    signed_wide_value_type old_coefficient = 0, coefficient = 1;
    value_type old_remainder = modulus, remainder = value();
    while (remainder != 0) {
      const value_type quotient = old_remainder / remainder;
      const value_type next_remainder = old_remainder % remainder;
      old_remainder = remainder;
      remainder = next_remainder;

      const signed_wide_value_type next_coefficient =
          old_coefficient - static_cast<signed_wide_value_type>(quotient) * coefficient;
      old_coefficient = coefficient;
      coefficient = next_coefficient;
    }
    assert(old_remainder == 1);
    old_coefficient %= static_cast<signed_wide_value_type>(modulus);
    if (old_coefficient < 0) old_coefficient += static_cast<signed_wide_value_type>(modulus);
    return modint(static_cast<value_type>(old_coefficient));
  }

  friend modint operator+(modint lhs, modint rhs) { return lhs += rhs; }
  friend modint operator-(modint lhs, modint rhs) { return lhs -= rhs; }
  friend modint operator*(modint lhs, modint rhs) { return lhs *= rhs; }
  friend modint operator/(modint lhs, modint rhs) { return lhs /= rhs; }
  friend bool operator==(modint lhs, modint rhs) { return lhs.value_ == rhs.value_; }
  friend bool operator!=(modint lhs, modint rhs) { return !(lhs == rhs); }

private:
  struct context {
    integer_type modulus = 0;
    integer_type negative_inverse = 0;
    integer_type r2 = 0;
  };

  static context &state() {
    static context ctx;
    return ctx;
  }

  static constexpr std::uint64_t max_modulus() {
    return Bits == 32 ? 0x7fffffffULL : 0x7fffffffffffffffULL;
  }

  template <typename T>
  static typename std::enable_if<std::is_signed<T>::value, std::uint64_t>::type normalize(T value) {
    const std::uint64_t modulus = mod();
    using unsigned_type = typename std::make_unsigned<T>::type;
    const unsigned_type magnitude = value < 0 ? unsigned_type{0} - static_cast<unsigned_type>(value) : static_cast<unsigned_type>(value);
    const std::uint64_t remainder = static_cast<std::uint64_t>(magnitude) % modulus;
    return value < 0 && remainder != 0 ? modulus - remainder : remainder;
  }

  template <typename T>
  static typename std::enable_if<!std::is_signed<T>::value, std::uint64_t>::type normalize(T value) {
    return static_cast<std::uint64_t>(value % mod());
  }

  static value_type encode(std::uint64_t value) {
    const context &ctx = state();
    assert(ctx.modulus.value() != 0);
    return reduce(static_cast<wide_value_type>(value) * ctx.r2.value());
  }

  static value_type reduce(wide_value_type value) {
    const context &ctx = state();
    assert(ctx.modulus.value() != 0);
    const value_type low = static_cast<value_type>(value);
    const value_type factor = low * ctx.negative_inverse.value();
    value += static_cast<wide_value_type>(factor) * ctx.modulus.value();
    value >>= Bits;
    value_type result = static_cast<value_type>(value);
    if (result >= ctx.modulus.value()) result -= ctx.modulus.value();
    return result;
  }

  integer_type value_;
};

using modint32 = modint<32>;
using modint64 = modint<64>;

template <int Bits> std::istream &operator>>(std::istream &is, modint<Bits> &value) {
  std::string token;
  if (!(is >> token)) return is;
  if (token.empty()) {
    is.setstate(std::ios::failbit);
    return is;
  }

  const bool negative = token[0] == '-';
  const std::size_t index = token[0] == '+' || negative ? 1 : 0;
  if (index == token.size()) {
    is.setstate(std::ios::failbit);
    return is;
  }

  const typename modint<Bits>::value_type modulus = modint<Bits>::mod();
  std::uint64_t remainder = 0;
  for (std::size_t i = index; i < token.size(); ++i) {
    const char character = token[i];
    if (character < '0' || character > '9') {
      is.setstate(std::ios::failbit);
      return is;
    }
    typename modint<Bits>::wide_value_type accumulator = remainder;
    accumulator = (accumulator * 10 + (character - '0')) % modulus;
    remainder = static_cast<std::uint64_t>(accumulator);
  }
  value = negative ? modint<Bits>(remainder == 0 ? 0 : modulus - remainder) : modint<Bits>(remainder);
  return is;
}

template <int Bits> std::ostream &operator<<(std::ostream &os, modint<Bits> value) { return os << value.value(); }
#endif // MODINT_HPP
