#ifndef WEILYCODER_NUMBER_POLLARD_RHO_STATIC_HPP
#define WEILYCODER_NUMBER_POLLARD_RHO_STATIC_HPP
#include "integer.hpp"
#include "pollard_rho.hpp"
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>

namespace detail {
// Fixed-capacity sink for constant evaluation. A 64-bit value has at most 63 prime factors counted with multiplicity.
struct pollard_rho_static_sink {
  std::array<std::uint64_t, 64> values{};
  int count = 0;

  constexpr void push_back(std::uint64_t value) {
    assert(count < 64);
    values[static_cast<std::size_t>(count)] = value;
    ++count;
  }

  // Insertion sort, because std::sort is not constexpr before C++20.
  constexpr void sort() {
    for (int i = 1; i < count; ++i) {
      const std::uint64_t key = values[static_cast<std::size_t>(i)];
      int j = i - 1;
      while (j >= 0 && values[static_cast<std::size_t>(j)] > key) {
        values[static_cast<std::size_t>(j + 1)] = values[static_cast<std::size_t>(j)];
        --j;
      }
      values[static_cast<std::size_t>(j + 1)] = key;
    }
  }
};
} // namespace detail

// One prime and its exponent in a compile-time factorization.
template <int Bits> struct static_factor_entry {
  uintn<Bits> prime{};
  int exponent = 0;
};

// Compile-time factorization result: ascending distinct primes with exponents. No 64-bit value has more than 15
// distinct prime factors (47# fits, 53# exceeds 2^64), so 16 entries are enough.
template <int Bits> struct static_factorization {
  std::array<static_factor_entry<Bits>, 16> values{};
  int count = 0;

  constexpr int size() const { return count; }
  constexpr bool empty() const { return count == 0; }
  constexpr const static_factor_entry<Bits> &operator[](int index) const { return values[static_cast<std::size_t>(index)]; }
  constexpr const static_factor_entry<Bits> *begin() const { return values.data(); }
  constexpr const static_factor_entry<Bits> *end() const { return values.data() + count; }
};

// Compile-time factorization result with multiplicity: ascending primes, each repeated per its exponent. A 64-bit value
// has at most 63 prime factors counted with multiplicity (2^63), so 64 entries are enough.
template <int Bits> struct static_prime_factors {
  std::array<uintn<Bits>, 64> values{};
  int count = 0;

  constexpr int size() const { return count; }
  constexpr bool empty() const { return count == 0; }
  constexpr const uintn<Bits> &operator[](int index) const { return values[static_cast<std::size_t>(index)]; }
  constexpr const uintn<Bits> *begin() const { return values.data(); }
  constexpr const uintn<Bits> *end() const { return values.data() + count; }
};

// Values below two have no prime factors. Otherwise the result holds ascending distinct primes paired with exponents
// and is built without heap allocation, so it can be produced in a constant expression.
template <int Bits> constexpr static_factorization<Bits> factorize_static(uintn<Bits> value) {
  static_assert(Bits == 32 || Bits == 64, "factorize_static supports 32-bit and 64-bit values");
  using value_type = typename detail::integer_types<Bits>::unsigned_type;

  static_factorization<Bits> result;
  if (value.value() < 2) return result;

  detail::pollard_rho_static_sink sink;
  detail::pollard_rho_factor_into(value.value(), sink);
  for (int i = 0; i < sink.count; ++i) {
    const std::uint64_t factor = sink.values[static_cast<std::size_t>(i)];
    if (result.count > 0 && result.values[static_cast<std::size_t>(result.count - 1)].prime.value() == factor) {
      ++result.values[static_cast<std::size_t>(result.count - 1)].exponent;
    } else {
      assert(result.count < 16);
      result.values[static_cast<std::size_t>(result.count)] = static_factor_entry<Bits>{uintn<Bits>(static_cast<value_type>(factor)), 1};
      ++result.count;
    }
  }
  return result;
}

// Values below two have no prime factors. Otherwise the result holds ascending primes with multiplicity and is built
// without heap allocation, so it can be produced in a constant expression.
template <int Bits> constexpr static_prime_factors<Bits> prime_factors_static(uintn<Bits> value) {
  static_assert(Bits == 32 || Bits == 64, "prime_factors_static supports 32-bit and 64-bit values");
  using value_type = typename detail::integer_types<Bits>::unsigned_type;

  static_prime_factors<Bits> result;
  if (value.value() < 2) return result;

  detail::pollard_rho_static_sink sink;
  detail::pollard_rho_factor_into(value.value(), sink);
  for (int i = 0; i < sink.count; ++i) {
    assert(result.count < 64);
    result.values[static_cast<std::size_t>(result.count)] = uintn<Bits>(static_cast<value_type>(sink.values[static_cast<std::size_t>(i)]));
    ++result.count;
  }
  return result;
}
#endif // WEILYCODER_NUMBER_POLLARD_RHO_STATIC_HPP
