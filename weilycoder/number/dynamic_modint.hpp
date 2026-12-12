#ifndef DYNAMIC_MODINT_HPP
#define DYNAMIC_MODINT_HPP
#include "modint.hpp"
#include <cassert>
#include <cstdint>

namespace detail {
// Runtime modulus: one set of Montgomery constants per <Bits, Id>, so several moduli of one width can coexist. The shared
// arithmetic lives in basic_modint; this source only owns the modulus and the constants derived from it.
template <int Bits, int Id> struct dynamic_modulus {
  using value_type = typename integer_types<Bits>::unsigned_type;
  using wide_value_type = typename integer_types<Bits * 2>::unsigned_type;

  // The modulus is shared by all values of this width and `Id`, and must be set before use.
  static void set_mod(std::uint64_t modulus) {
    assert(modulus > 1 && (modulus & 1) && modulus <= modint_max_modulus<Bits>);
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

  static value_type negative_inverse() { return negative_inverse_; }
  static value_type one() { return one_; }
  static value_type r2() { return r2_; }

private:
  static inline value_type modulus_ = 0;
  static inline value_type negative_inverse_ = 0;
  static inline value_type one_ = 0;
  static inline value_type r2_ = 0;
};
} // namespace detail

// `Id` starts at zero for every width; a second modulus of the same width needs its own id, e.g. `dynamic_modint<32, 1>`.
template <int Bits, int Id = 0> using dynamic_modint = detail::basic_modint<Bits, detail::dynamic_modulus<Bits, Id>>;
using dynamic_modint32 = dynamic_modint<32>;
using dynamic_modint64 = dynamic_modint<64>;
#endif // DYNAMIC_MODINT_HPP
