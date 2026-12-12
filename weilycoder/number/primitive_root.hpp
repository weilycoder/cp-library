#ifndef WEILYCODER_NUMBER_PRIMITIVE_ROOT_HPP
#define WEILYCODER_NUMBER_PRIMITIVE_ROOT_HPP
#include "pollard_rho_static.hpp"
#include "primality.hpp"
#include <numeric>

// Returns the least primitive root modulo value, or zero when none exists. Zero and one have no primitive roots.
// The fixed-capacity factorization makes this usable in C++17 constant expressions as well as at runtime.
template <int Bits> constexpr uintn<Bits> primitive_root(uintn<Bits> value) {
  static_assert(Bits == 32 || Bits == 64, "primitive_root supports 32-bit and 64-bit values");
  using value_type = typename detail::integer_types<Bits>::unsigned_type;

  const value_type modulus = value.value();
  if (modulus == 2) return uintn<Bits>(1);
  if (modulus == 4) return uintn<Bits>(3);
  if (modulus < 2 || modulus % 4 == 0) return uintn<Bits>(0);

  // Primitive roots exist exactly for 2, 4, odd prime powers, and twice odd prime powers.
  const value_type odd_part = modulus % 2 == 0 ? modulus / 2 : modulus;
  const auto factors = factorize_static(uintn<Bits>(odd_part));
  if (factors.size() != 1) return uintn<Bits>(0);

  const value_type phi = static_cast<value_type>(odd_part - odd_part / factors[0].prime.value());
  const auto phi_factors = factorize_static(uintn<Bits>(phi));
  for (value_type candidate = 2; candidate < modulus; ++candidate) {
    if (std::gcd(candidate, modulus) != 1) continue;
    bool valid = true;
    for (const auto &factor : phi_factors) {
      if (detail::primality_pow_mod<Bits>(candidate, static_cast<value_type>(phi / factor.prime.value()), modulus) == 1) {
        valid = false;
        break;
      }
    }
    if (valid) return uintn<Bits>(candidate);
  }
  return uintn<Bits>(0);
}
#endif // WEILYCODER_NUMBER_PRIMITIVE_ROOT_HPP
