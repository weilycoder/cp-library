# 编译期质因数分解（Pollard-Rho）

头文件：`weilycoder/number/pollard_rho_static.hpp`

`factorize_static(uintn<Bits>)` 和 `prime_factors_static(uintn<Bits>)` 是 [运行期 Pollard-Rho](pollard_rho.md) 的编译期版本。结果放在固定容量数组中，不使用堆分配，因此可以用于 `constexpr` 变量和 `static_assert`。支持 `Bits` 为 32 或 64。

```cpp
#include "weilycoder/number/pollard_rho_static.hpp"

constexpr auto pairs = factorize_static(uintn<64>(1000000016000000063ull));
static_assert(pairs.size() == 2);
static_assert(pairs[0].prime.value() == 1000000007ull);
static_assert(pairs[0].exponent == 1);
static_assert(pairs[1].prime.value() == 1000000009ull);

constexpr auto flat = prime_factors_static(uintn<64>(12));
static_assert(flat.size() == 3);
static_assert(flat[0].value() == 2);
static_assert(flat[2].value() == 3);
```

上面的例子在 GCC 和 Clang 的默认常量表达式限额下都能编译；更难的输入需要的参数见“性能”。

## API

| 函数 | 返回类型 | 说明 |
| --- | --- | --- |
| `factorize_static(uintn<Bits> value)` | `constexpr static_factorization<Bits>` | 结果语义同 `factorize`：升序的（质因数，指数）对，每个质因数只出现一次 |
| `prime_factors_static(uintn<Bits> value)` | `constexpr static_prime_factors<Bits>` | 结果语义同 `prime_factors`：升序的质因数，保留重数 |

`Bits` 只能是 32 或 64，其他位宽会触发 `static_assert`。

结果类型：

| 类型 | 元素 | 接口 |
| --- | --- | --- |
| `static_factorization<Bits>` | `static_factor_entry<Bits>`，含 `prime` 与 `exponent` | `size()`、`empty()`、`operator[]`、`begin()`/`end()` |
| `static_prime_factors<Bits>` | `uintn<Bits>` | `size()`、`empty()`、`operator[]`、`begin()`/`end()` |

`size()` 返回 `int`，结果支持 `range-for`。

## 行为

- 小于 2 的输入（`0` 和 `1`）没有质因数，返回空结果。
- 结果按质数升序排列；输入为质数时返回该质数本身（指数为 1）。
- 指数类型为 `int`，对 64 位输入最多为 63。
- `static_factorization` 最多保存 16 个不同质因数。64 位内不同质因数最多 15 个（`47# = 614889782588491410` 可以，`53#` 已超过 `2^64`），该上界由类型容量保证。
- `static_prime_factors` 最多保存 64 个质因数（含重数）。64 位内最多 63 个（`2^63`），32 位内最多 31 个。
- 结果与运行期版本完全一致：两边共用同一趟试除、Brent 圈检测和常数 `c` 递增逻辑。
- 两个函数也可以在运行期调用，此时只是不分配堆内存。

## 性能

- 编译期分解受编译器常量表达式限额约束。Clang 默认 `-fconstexpr-steps=1048576`：`1000000016000000063` 这类 1e9 级半素数在默认限额内即可编译，接近 `2^64` 的半素数（如 `4294967279 * 4294967291`）约需 1.1M 步，建议加 `-fconstexpr-steps=4000000`。
- GCC 16 在默认限额下可以通过；旧版本若报错可调高 `-fconstexpr-ops-limit`。GCC 的循环次数上限默认足够覆盖最坏的块大小。
- 编译期分解的耗时按输入增长：1e9 级半素数通常不到一秒，接近 `2^64` 的半素数在本机约 1–4 秒。把结果存进 `constexpr auto` 再复用，避免每个 `static_assert` 都重新求值。

## 实现要点

头文件复用 `pollard_rho.hpp` 中的 `pollard_rho_factor_into`，只额外提供编译期 Sink：因子写进 `std::array`，排序使用插入排序（`std::sort` 到 C++20 才是 `constexpr`）。因此编译期和运行期共享试除、Brent 圈检测、gcd 批量化和常数 `c` 递增逻辑，不会出现两份算法。

编译期结果元素使用自定义的 `static_factor_entry` 而不是 `std::pair`，因为 C++17 中 `std::pair` 的赋值运算符不是 `constexpr`。
