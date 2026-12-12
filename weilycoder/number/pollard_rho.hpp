#ifndef WEILYCODER_NUMBER_POLLARD_RHO_HPP
#define WEILYCODER_NUMBER_POLLARD_RHO_HPP
#include "integer.hpp"
#include "primality.hpp"
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

namespace detail {
// Returns (value * value + offset) mod modulus for an offset below modulus, picking the branch that cannot overflow.
constexpr std::uint64_t pollard_rho_advance(std::uint64_t value, std::uint64_t offset, std::uint64_t modulus) {
  const std::uint64_t squared = primality_mul_mod<64>(value, value, modulus);
  const std::uint64_t threshold = modulus - offset;
  return squared >= threshold ? squared - threshold : squared + offset;
}

// Brent's cycle detection on f(x) = x^2 + offset. The value must be odd, greater than one and composite. Offsets are
// tried in turn, so no random source is needed and the returned divisor is reproducible.
constexpr std::uint64_t pollard_rho_find_factor(std::uint64_t value) {
  constexpr std::uint64_t batch_size = 128;

  for (std::uint64_t addend = 1;; ++addend) {
    const std::uint64_t offset = addend % value;
    std::uint64_t hare = 2;
    std::uint64_t divisor = 1;

    // Once per power of two the tortoise is moved onto the hare, and the hare then walks twice that many steps.
    for (std::uint64_t block = 1; divisor == 1; block *= 2) {
      const std::uint64_t tortoise = hare;
      for (std::uint64_t step = 0; step < block; ++step) hare = pollard_rho_advance(hare, offset, value);

      for (std::uint64_t done = 0; done < block && divisor == 1;) {
        const std::uint64_t count = std::min(batch_size, block - done);
        const std::uint64_t checkpoint = hare;
        std::uint64_t product = 1;
        for (std::uint64_t step = 0; step < count; ++step) {
          hare = pollard_rho_advance(hare, offset, value);
          product = primality_mul_mod<64>(product, tortoise > hare ? tortoise - hare : hare - tortoise, value);
        }
        divisor = std::gcd(product, value);
        done += count;

        // A gcd equal to the value means the whole batch shares a factor with it, so the batch is replayed step by step
        // to find the first difference that yields a proper divisor.
        if (divisor == value) {
          hare = checkpoint;
          divisor = 1;
          for (std::uint64_t step = 0; step < count && divisor == 1; ++step) {
            hare = pollard_rho_advance(hare, offset, value);
            divisor = std::gcd(tortoise > hare ? tortoise - hare : hare - tortoise, value);
          }
        }
      }
    }

    if (divisor != value) return divisor;
  }
}

// Collects the prime factors of value. The sink must provide push_back(std::uint64_t).
template <class Sink> constexpr void pollard_rho_collect(std::uint64_t value, Sink &factors) {
  if (value == 1) return;
  if (is_prime(uintn<64>(value))) {
    factors.push_back(value);
    return;
  }
  const std::uint64_t divisor = pollard_rho_find_factor(value);
  pollard_rho_collect(divisor, factors);
  pollard_rho_collect(value / divisor, factors);
}

// Factors remaining into ascending order using trial division followed by Pollard-Rho. Sinks provide push_back and
// sort, so the runtime entry points and the compile-time ones in pollard_rho_static.hpp share this algorithm.
template <class Sink> constexpr void pollard_rho_factor_into(std::uint64_t remaining, Sink &factors) {
  constexpr std::uint64_t small_primes[] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
  for (const std::uint64_t prime : small_primes) {
    while (remaining % prime == 0) {
      factors.push_back(prime);
      remaining /= prime;
    }
  }
  if (remaining > 1) pollard_rho_collect(remaining, factors);
  factors.sort();
}

// Runtime sink. std::vector and std::sort cannot be used in constant expressions.
struct pollard_rho_vector_sink {
  std::vector<std::uint64_t> &values;

  void push_back(std::uint64_t value) { values.push_back(value); }
  void sort() { std::sort(values.begin(), values.end()); }
};
} // namespace detail

// Values below two have no prime factors. Otherwise the result is ascending, each prime repeated once per its exponent.
template <int Bits> std::vector<uintn<Bits>> prime_factors(uintn<Bits> value) {
  static_assert(Bits == 32 || Bits == 64, "prime_factors supports 32-bit and 64-bit values");
  using value_type = typename detail::integer_types<Bits>::unsigned_type;

  std::vector<std::uint64_t> factors;
  if (value.value() < 2) return {};
  detail::pollard_rho_vector_sink sink{factors};
  detail::pollard_rho_factor_into(value.value(), sink);

  std::vector<uintn<Bits>> result;
  result.reserve(factors.size());
  for (const std::uint64_t factor : factors) result.emplace_back(static_cast<value_type>(factor));
  return result;
}

// Values below two have no prime factors. Otherwise the result holds ascending distinct primes paired with exponents.
template <int Bits> std::vector<std::pair<uintn<Bits>, int>> factorize(uintn<Bits> value) {
  static_assert(Bits == 32 || Bits == 64, "factorize supports 32-bit and 64-bit values");

  std::vector<std::pair<uintn<Bits>, int>> result;
  for (const uintn<Bits> factor : prime_factors(value)) {
    if (!result.empty() && result.back().first.value() == factor.value()) ++result.back().second;
    else result.emplace_back(factor, 1);
  }
  return result;
}
#endif // WEILYCODER_NUMBER_POLLARD_RHO_HPP
