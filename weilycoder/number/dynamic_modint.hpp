#ifndef WEILYCODER_NUMBER_DYNAMIC_MODINT_HPP
#define WEILYCODER_NUMBER_DYNAMIC_MODINT_HPP
#include "modint.hpp"
#include <cassert>
#include <cstdint>
#include <optional>

namespace detail {
// Runtime source: one context per <Bits, Id>, so several moduli of one width can coexist.
template <int Bits, int Id> struct dynamic_modulus {
  using value_type = typename integer_types<Bits>::unsigned_type;
  static constexpr bool is_static = false;

  // The modulus is shared by all values of this width and `Id`, and must be set before use.
  static void set_mod(std::uint64_t modulus) {
    context_ = montgomery_context<Bits>(modulus);
  }

  static value_type mod() { return context().mod(); }

  static const montgomery_context<Bits> &context() {
    assert(context_.has_value());
    return *context_;
  }

private:
  static inline std::optional<montgomery_context<Bits>> context_;
};
} // namespace detail

// `Id` starts at zero for every width; a second modulus of the same width needs its own id, e.g. `dynamic_modint<32, 1>`.
template <int Bits, int Id = 0> using dynamic_modint = detail::basic_modint<Bits, detail::dynamic_modulus<Bits, Id>>;
using dynamic_modint32 = dynamic_modint<32>;
using dynamic_modint64 = dynamic_modint<64>;
#endif // WEILYCODER_NUMBER_DYNAMIC_MODINT_HPP
