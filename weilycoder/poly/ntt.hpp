#ifndef WEILYCODER_POLY_NTT_HPP
#define WEILYCODER_POLY_NTT_HPP
#include "../number/montgomery.hpp"
#include "../number/primitive_root.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>

// Input and output use the same domain; butterflies always use Montgomery residues.
template <uint32_t mod, uint32_t root = primitive_root<32>(mod), bool montgomery_input = false> void ntt(std::vector<uint32_t> &A) {
  static_assert(root > 1 && root < mod, "NTT requires a primitive root in [2, mod)");
  static_assert(mod > 1 && (mod & 1) && mod <= montgomery_context<32>::max_modulus(), "NTT requires an odd Montgomery modulus");
  static constexpr montgomery_context<32> ctx(mod);
  assert(!A.empty() && (A.size() & (A.size() - 1)) == 0 && (mod - 1) % A.size() == 0);
  for (auto &value : A) {
    assert(value < mod);
    if constexpr (!montgomery_input) value = ctx.encode(value);
  }
  const size_t k = static_cast<size_t>(__builtin_ctzll(static_cast<unsigned long long>(A.size())));
  for (size_t h = k; h-- > 0;) {
    const uint32_t wn = ctx.pow(ctx.encode(root), (mod - 1) >> (h + 1));
    const size_t step = static_cast<size_t>(1) << h;
    for (size_t j = 0; j < A.size(); j += step * 2) {
      uint32_t w = ctx.one();
      for (size_t i = 0; i < step; ++i) {
        const uint32_t x = A[j + i], y = A[j + i + step];
        A[j + i] = ctx.add(x, y);
        A[j + i + step] = ctx.mul(ctx.sub(x, y), w);
        w = ctx.mul(w, wn);
      }
    }
  }
  if constexpr (!montgomery_input) {
    for (auto &value : A) value = ctx.decode(value);
  }
}

template <uint32_t mod, uint32_t root = primitive_root<32>(mod), bool montgomery_input = false> void intt(std::vector<uint32_t> &A) {
  static_assert(mod > 1 && (mod & 1) && mod <= montgomery_context<32>::max_modulus(), "NTT requires an odd Montgomery modulus");
  static constexpr montgomery_context<32> ctx(mod);
  assert(!A.empty() && (A.size() & (A.size() - 1)) == 0 && (mod - 1) % A.size() == 0);
  for (auto &value : A) {
    assert(value < mod);
    if constexpr (!montgomery_input) value = ctx.encode(value);
  }
  const size_t k = static_cast<size_t>(__builtin_ctzll(static_cast<unsigned long long>(A.size())));
  for (size_t h = 0; h < k; ++h) {
    const uint32_t wn = ctx.pow(ctx.encode(root), (mod - 1) >> (h + 1));
    const size_t step = static_cast<size_t>(1) << h;
    for (size_t j = 0; j < A.size(); j += step * 2) {
      uint32_t w = ctx.one();
      for (size_t i = 0; i < step; ++i) {
        const uint32_t x = A[j + i], y = ctx.mul(A[j + i + step], w);
        A[j + i] = ctx.add(x, y);
        A[j + i + step] = ctx.sub(x, y);
        w = ctx.mul(w, wn);
      }
    }
  }
  std::reverse(A.begin() + 1, A.end());
  const uint32_t inv_n = ctx.pow(ctx.encode(static_cast<uint32_t>(A.size())), mod - 2);
  if constexpr (montgomery_input)
    for (auto &value : A) value = ctx.mul(value, inv_n);
  else
    for (auto &value : A) value = ctx.decode(ctx.mul(value, inv_n));
}
#endif // WEILYCODER_POLY_NTT_HPP
