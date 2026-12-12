# 质因数分解（Pollard-Rho）

头文件：`weilycoder/number/pollard_rho.hpp`

`factorize(uintn<Bits>)` 和 `prime_factors(uintn<Bits>)` 把无符号整数分解为质因数，支持 `Bits` 为 32 或 64，并覆盖对应位宽的完整取值范围。

编译期版本在单独的头文件 `weilycoder/number/pollard_rho_static.hpp` 中，见 [编译期质因数分解](pollard_rho_static.md)。这样只使用运行期分解时不会把编译期结果类型和常量求值代码带进源文件。

```cpp
#include "weilycoder/number/pollard_rho.hpp"

auto pairs = factorize(uintn<64>(1000000016000000063ull));
// {{1000000007, 1}, {1000000009, 1}}

auto flat = prime_factors(uintn<64>(12));
// {2, 2, 3}
```

## API

| 函数 | 返回类型 | 说明 |
| --- | --- | --- |
| `factorize(uintn<Bits> value)` | `std::vector<std::pair<uintn<Bits>, int>>` | 升序的（质因数，指数）对，每个质因数只出现一次 |
| `prime_factors(uintn<Bits> value)` | `std::vector<uintn<Bits>>` | 升序的质因数，保留重数，即每个质因数重复指数次 |

`Bits` 只能是 32 或 64，其他位宽会触发 `static_assert`。

## 行为

- 小于 2 的输入（`0` 和 `1`）没有质因数，返回空 `std::vector`。
- 结果按质数升序排列；输入为质数时返回该质数本身（指数为 1）。
- 指数类型为 `int`，对 64 位输入最多为 63。
- `factorize` 只是把 `prime_factors` 的相邻相同质数合并，两个函数的结果一致。

## 性能

- 先按 `2, 3, 5, ..., 37` 试除，剩余部分才进入 Pollard-Rho。
- Pollard-Rho 对合数 `n` 的期望复杂度为 O(n^(1/4)) 次模乘；64 位半素数（两个约 32 位的质因数之积）在常见机器上约需数毫秒。
- 素性判定复用 `is_prime` 的确定性 Miller–Rabin，因此分解结果不依赖概率性判定。
- 算法不使用随机数：多项式 `f(x) = x^2 + c` 的常数 `c` 从 1 开始递增尝试，同一输入的输出总是相同，便于复现和调试。

## 实现要点

模乘沿用 `primality.hpp` 的双倍位宽实现，64 位乘积不会在取模前溢出。

Pollard-Rho 使用 Brent 的圈检测：每轮把“乌龟”移到“兔子”当前位置，再让兔子按 2 的幂次倍增步数前进。求 gcd 时把连续 128 步的 `|x - y|` 累乘成一批，再对整批求 gcd，从而把大部分 gcd 合并进批量乘法的取模运算。若某批的 gcd 等于 `n`，说明批内某一步才产生了真因子，于是从该批起点逐步重放，找到第一个与 `n` 的 gcd 落在 `(1, n)` 内的差。

单次尝试可能因圈长过短而只得到平凡因子，此时换下一个常数 `c` 重试；分解出的因子再分别递归判定素性与继续分解。两个公开函数共享同一趟分解。

因子收集通过一个提供 `push_back` 与 `sort` 的 Sink 模板完成，运行期使用 `std::vector` 和 `std::sort`。编译期版本在 `pollard_rho_static.hpp` 中提供 `std::array` 与插入排序的 Sink，并复用同一个 `pollard_rho_factor_into`，因此两边不会出现两份算法。
