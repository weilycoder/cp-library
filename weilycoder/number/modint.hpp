#ifndef MODINT_HPP
#define MODINT_HPP
#include "integer.hpp"
#include <cassert>
#include <cstdint>
#include <istream>
#include <ostream>
#include <streambuf>
#include <type_traits>

namespace detail {
template <typename> inline constexpr bool dependent_false = false;

// Twice the modulus stays below 2^Bits, which the reduction relies on.
template <int Bits> inline constexpr std::uint64_t modint_max_modulus = (std::uint64_t{1} << (Bits - 1)) - 1;

// Montgomery arithmetic shared by the compile-time and the runtime modulus versions. `ModulusSource` supplies the modulus
// and its Montgomery constants: `static_modulus` as compile-time constants, `dynamic_modulus` as the state set_mod writes.
template <int Bits, typename ModulusSource> class basic_modint {
  static_assert(Bits == 32 || Bits == 64, "modint supports 32-bit and 64-bit values");
  // Completing the source here makes the modulus checks inside static_modulus fire as soon as a modint type is used.
  static_assert(sizeof(ModulusSource) != 0, "the modulus source must be a complete type");

public:
  using value_type = typename integer_types<Bits>::unsigned_type;
  using wide_value_type = typename integer_types<Bits * 2>::unsigned_type;

  static constexpr std::uint64_t max_modulus() { return modint_max_modulus<Bits>; }

  constexpr basic_modint() : value_(0) {}

  template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
  constexpr basic_modint(T value) : value_(encode(normalize(value))) {}

  // Only a modulus source with mutable state defines this; calling it on the compile-time version fails to compile.
  static void set_mod(std::uint64_t modulus) { ModulusSource::set_mod(modulus); }

  static constexpr value_type mod() { return ModulusSource::mod(); }

  constexpr value_type value() const { return reduce(value_); }
  constexpr operator value_type() const { return value(); }

  constexpr basic_modint &operator+=(basic_modint rhs) {
    const value_type modulus = mod();
    value_ += rhs.value_;
    if (value_ >= modulus) value_ -= modulus;
    return *this;
  }

  constexpr basic_modint &operator-=(basic_modint rhs) {
    value_ = value_ >= rhs.value_ ? value_ - rhs.value_ : value_ + mod() - rhs.value_;
    return *this;
  }

  constexpr basic_modint &operator*=(basic_modint rhs) {
    value_ = reduce(static_cast<wide_value_type>(value_) * rhs.value_);
    return *this;
  }

  constexpr basic_modint &operator/=(basic_modint rhs) { return *this *= rhs.inv(); }

  // `one()` is one in Montgomery form, which keeps increment, decrement and the power seed free of conversions.
  constexpr basic_modint &operator++() { return *this += from_encoded(ModulusSource::one()); }
  constexpr basic_modint operator++(int) {
    basic_modint previous = *this;
    ++*this;
    return previous;
  }

  constexpr basic_modint &operator--() { return *this -= from_encoded(ModulusSource::one()); }
  constexpr basic_modint operator--(int) {
    basic_modint previous = *this;
    --*this;
    return previous;
  }

  constexpr basic_modint operator+() const { return *this; }
  constexpr basic_modint operator-() const { return from_encoded(value_ == 0 ? 0 : mod() - value_); }

  constexpr basic_modint pow(std::uint64_t exponent) const {
    basic_modint result = from_encoded(ModulusSource::one());
    for (basic_modint base = *this; exponent != 0; exponent >>= 1, base *= base) {
      if (exponent & 1) result *= base;
    }
    return result;
  }

  // Extended Euclid on the signed double width; only valid when the modulus and the value are coprime.
  constexpr basic_modint inv() const {
    const value_type modulus = mod();
    value_type old_remainder = modulus, remainder = value();
    signed_wide_type old_coefficient = 0, coefficient = 1;
    while (remainder != 0) {
      const value_type quotient = old_remainder / remainder;
      // std::swap is not constexpr before C++20, so both pairs are rotated by hand.
      const value_type next_remainder = static_cast<value_type>(old_remainder % remainder);
      old_remainder = remainder;
      remainder = next_remainder;
      const signed_wide_type next_coefficient = old_coefficient - static_cast<signed_wide_type>(quotient) * coefficient;
      old_coefficient = coefficient;
      coefficient = next_coefficient;
    }
    assert(old_remainder == 1);
    old_coefficient %= modulus;
    if (old_coefficient < 0) old_coefficient += modulus;
    return basic_modint(static_cast<value_type>(old_coefficient));
  }

  friend constexpr basic_modint operator+(basic_modint lhs, basic_modint rhs) { return lhs += rhs; }
  friend constexpr basic_modint operator-(basic_modint lhs, basic_modint rhs) { return lhs -= rhs; }
  friend constexpr basic_modint operator*(basic_modint lhs, basic_modint rhs) { return lhs *= rhs; }
  friend constexpr basic_modint operator/(basic_modint lhs, basic_modint rhs) { return lhs /= rhs; }
  friend constexpr bool operator==(basic_modint lhs, basic_modint rhs) { return lhs.value_ == rhs.value_; }
  friend constexpr bool operator!=(basic_modint lhs, basic_modint rhs) { return lhs.value_ != rhs.value_; }

private:
  using signed_wide_type = typename integer_types<Bits * 2>::signed_type;

  value_type value_;

  // Wraps an already encoded value instead of running it through the constructor.
  static constexpr basic_modint from_encoded(value_type value) {
    basic_modint result;
    result.value_ = value;
    return result;
  }

  // Returns value * 2^(-Bits) mod modulus for any value below modulus * 2^Bits.
  static constexpr value_type reduce(wide_value_type value) {
    const value_type modulus = mod();
    const value_type factor = static_cast<value_type>(value) * ModulusSource::negative_inverse();
    value += static_cast<wide_value_type>(factor) * modulus;
    value >>= Bits;
    const value_type result = static_cast<value_type>(value);
    return result >= modulus ? result - modulus : result;
  }

  static constexpr value_type encode(value_type value) { return reduce(static_cast<wide_value_type>(value) * ModulusSource::r2()); }

  template <typename T> static constexpr value_type normalize(T value) {
    const value_type modulus = mod();
    if constexpr (std::is_signed_v<T>) {
      // Negate inside the source width, so narrow types such as short and char keep their modulus of 2^width.
      using unsigned_type = std::make_unsigned_t<T>;
      const unsigned_type magnitude = static_cast<unsigned_type>(value < 0 ? unsigned_type{0} - static_cast<unsigned_type>(value) : value);
      const std::uint64_t remainder = magnitude % modulus;
      return static_cast<value_type>(value < 0 && remainder != 0 ? modulus - remainder : remainder);
    } else {
      return static_cast<value_type>(value % modulus);
    }
  }
};

// Compile-time modulus: every Montgomery constant is a constant expression, so the whole class can be constant-evaluated.
template <int Bits, std::uint64_t ModulusValue> struct static_modulus {
  using value_type = typename integer_types<Bits>::unsigned_type;
  using wide_value_type = typename integer_types<Bits * 2>::unsigned_type;

  static_assert(ModulusValue > 1, "the modulus must be greater than one");
  static_assert((ModulusValue & 1) != 0, "the modulus must be odd");
  static_assert(ModulusValue <= modint_max_modulus<Bits>, "the modulus must not exceed max_modulus()");

  static constexpr value_type mod() { return static_cast<value_type>(ModulusValue); }
  static constexpr value_type negative_inverse() { return negative_inverse_; }
  static constexpr value_type one() { return one_; }
  static constexpr value_type r2() { return r2_; }

  // The compile-time version has no runtime modulus, so this is only reached when set_mod is called on it.
  static void set_mod(std::uint64_t) {
    static_assert(dependent_false<value_type>, "static_modint takes its modulus as a template argument");
  }

private:
  // Newton iteration: every round doubles the number of low bits in which `inverse` is correct.
  static constexpr value_type compute_negative_inverse() {
    value_type inverse = 1;
    for (int width = 2; width <= Bits; width *= 2) inverse *= 2 - mod() * inverse;
    return static_cast<value_type>(0 - inverse);
  }

  static constexpr value_type negative_inverse_ = compute_negative_inverse();
  static constexpr value_type one_ = static_cast<value_type>((wide_value_type{1} << Bits) % mod()); // one in Montgomery form
  static constexpr value_type r2_ = static_cast<value_type>(static_cast<wide_value_type>(one_) * one_ % mod());
};
} // namespace detail

// The original `modint` name denotes the compile-time modulus version; the runtime version is `dynamic_modint`.
template <int Bits, std::uint64_t Modulus> using static_modint = detail::basic_modint<Bits, detail::static_modulus<Bits, Modulus>>;
template <int Bits, std::uint64_t Modulus> using modint = static_modint<Bits, Modulus>;
template <std::uint64_t Modulus> using modint32 = static_modint<32, Modulus>;
template <std::uint64_t Modulus> using modint64 = static_modint<64, Modulus>;

// Accumulates the digits modulo the modulus straight from the stream buffer, so arbitrarily long tokens are accepted.
template <int Bits, typename ModulusSource> std::istream &operator>>(std::istream &is, detail::basic_modint<Bits, ModulusSource> &value) {
  using modint_type = detail::basic_modint<Bits, ModulusSource>;
  using value_type = typename modint_type::value_type;
  using wide_value_type = typename modint_type::wide_value_type;
  const value_type modulus = modint_type::mod();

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

template <int Bits, typename ModulusSource> std::ostream &operator<<(std::ostream &os, detail::basic_modint<Bits, ModulusSource> value) {
  return os << value.value();
}
#endif // MODINT_HPP
