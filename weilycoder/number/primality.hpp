#ifndef WEILYCODER_NUMBER_PRIMALITY_HPP
#define WEILYCODER_NUMBER_PRIMALITY_HPP
#include "integer.hpp"
#include <cstdint>

namespace detail {
template <int Bits> using primality_wide_type = typename integer_types<Bits * 2>::unsigned_type;

template <int Bits>
constexpr typename integer_types<Bits>::unsigned_type primality_mul_mod(typename integer_types<Bits>::unsigned_type lhs,
                                                                        typename integer_types<Bits>::unsigned_type rhs,
                                                                        typename integer_types<Bits>::unsigned_type modulus) {
  using value_type = typename integer_types<Bits>::unsigned_type;
  using wide_type = primality_wide_type<Bits>;
  return static_cast<value_type>(static_cast<wide_type>(lhs) * rhs % modulus);
}

template <int Bits>
constexpr typename integer_types<Bits>::unsigned_type primality_pow_mod(typename integer_types<Bits>::unsigned_type base,
                                                                        typename integer_types<Bits>::unsigned_type exponent,
                                                                        typename integer_types<Bits>::unsigned_type modulus) {
  using value_type = typename integer_types<Bits>::unsigned_type;
  value_type result = 1;
  while (exponent != 0) {
    if (exponent & 1) result = primality_mul_mod<Bits>(result, base, modulus);
    base = primality_mul_mod<Bits>(base, base, modulus);
    exponent >>= 1;
  }
  return result;
}
} // namespace detail

// Deterministic Miller-Rabin for the complete 32-bit and 64-bit unsigned ranges. Usable in constant expressions.
template <int Bits> constexpr bool is_prime(uintn<Bits> value) {
  static_assert(Bits == 32 || Bits == 64, "is_prime supports 32-bit and 64-bit values");
  using value_type = typename detail::integer_types<Bits>::unsigned_type;

  const value_type n = value.value();
  if (n < 2) return false;

  constexpr std::uint32_t small_primes[] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
  for (std::uint32_t prime : small_primes) {
    if (n % prime == 0) return n == prime;
  }

  value_type odd_part = n - 1;
  unsigned int powers_of_two = 0;
  while ((odd_part & 1) == 0) {
    odd_part >>= 1;
    ++powers_of_two;
  }

  constexpr std::uint64_t witnesses[] = {2, 325, 9375, 28178, 450775, 9780504, 1795265022};
  for (std::uint64_t witness : witnesses) {
    const value_type base = static_cast<value_type>(witness % static_cast<std::uint64_t>(n));
    if (base == 0) continue;

    value_type result = detail::primality_pow_mod<Bits>(base, odd_part, n);
    if (result == 1 || result == n - 1) continue;

    bool is_composite = true;
    for (unsigned int i = 1; i < powers_of_two; ++i) {
      result = detail::primality_mul_mod<Bits>(result, result, n);
      if (result == n - 1) {
        is_composite = false;
        break;
      }
    }
    if (is_composite) return false;
  }
  return true;
}
#endif // WEILYCODER_NUMBER_PRIMALITY_HPP
