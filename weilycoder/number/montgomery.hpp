#ifndef WEILYCODER_NUMBER_MONTGOMERY_HPP
#define WEILYCODER_NUMBER_MONTGOMERY_HPP
#include "integer.hpp"
#include <cassert>
#include <cstdint>

// Instance-owned Montgomery arithmetic. No global modulus state is used.
// The modulus must be odd, greater than one, and at most 2^(Bits - 1) - 1.
template <int Bits> class montgomery_context {
  static_assert(Bits == 32 || Bits == 64, "Montgomery arithmetic supports 32-bit and 64-bit values");

public:
  using value_type = typename detail::integer_types<Bits>::unsigned_type;
  using wide_value_type = typename detail::integer_types<Bits * 2>::unsigned_type;

  static constexpr std::uint64_t max_modulus() { return (std::uint64_t{1} << (Bits - 1)) - 1; }

  explicit constexpr montgomery_context(std::uint64_t modulus) : modulus_(0), negative_inverse_(0), one_(0), r2_(0) {
    assert(modulus > 1 && (modulus & 1) && modulus <= max_modulus());
    modulus_ = static_cast<value_type>(modulus);
    // Newton iteration doubles the number of correct low bits each round.
    value_type inverse = 1;
    for (int width = 2; width <= Bits; width *= 2) inverse *= 2 - modulus_ * inverse;
    negative_inverse_ = static_cast<value_type>(0 - inverse);
    one_ = static_cast<value_type>((wide_value_type{1} << Bits) % modulus_);
    r2_ = static_cast<value_type>(static_cast<wide_value_type>(one_) * one_ % modulus_);
  }

  constexpr value_type mod() const { return modulus_; }
  constexpr value_type one() const { return one_; }

  // encode accepts an ordinary residue in [0, mod()); decode accepts a Montgomery residue.
  constexpr value_type encode(value_type value) const { return reduce(static_cast<wide_value_type>(value) * r2_); }
  constexpr value_type decode(value_type value) const { return reduce(value); }

  // All arithmetic operands and results are Montgomery residues in [0, mod()).
  constexpr value_type add(value_type lhs, value_type rhs) const {
    const value_type result = lhs + rhs;
    return result >= modulus_ ? result - modulus_ : result;
  }

  constexpr value_type sub(value_type lhs, value_type rhs) const { return lhs >= rhs ? lhs - rhs : lhs + modulus_ - rhs; }

  constexpr value_type mul(value_type lhs, value_type rhs) const { return reduce(static_cast<wide_value_type>(lhs) * rhs); }

  constexpr value_type pow(value_type base, std::uint64_t exponent) const {
    value_type result = one_;
    for (; exponent != 0; exponent >>= 1, base = mul(base, base)) {
      if (exponent & 1) result = mul(result, base);
    }
    return result;
  }

private:
  value_type modulus_;
  value_type negative_inverse_;
  value_type one_;
  value_type r2_;

  // Returns value * 2^(-Bits) mod modulus for value below modulus * 2^Bits.
  constexpr value_type reduce(wide_value_type value) const {
    const value_type factor = static_cast<value_type>(value) * negative_inverse_;
    value += static_cast<wide_value_type>(factor) * modulus_;
    value >>= Bits;
    const value_type result = static_cast<value_type>(value);
    return result >= modulus_ ? result - modulus_ : result;
  }
};
#endif // WEILYCODER_NUMBER_MONTGOMERY_HPP
