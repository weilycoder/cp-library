# 原根

头文件：`weilycoder/number/primitive_root.hpp`

```cpp
#include "weilycoder/number/primitive_root.hpp"

static_assert(primitive_root(uintn<32>(17)).value() == 3);
static_assert(primitive_root(uintn<64>(14)).value() == 3);
static_assert(primitive_root(uintn<32>(8)).value() == 0);

int main() {
  auto root = primitive_root(uintn<64>(998244353)); // 3
  return root.value() == 3 ? 0 : 1;
}
```

## API

| 函数 | 返回类型 | 说明 |
| --- | --- | --- |
| `primitive_root(uintn<Bits> value)` | `uintn<Bits>` | 返回模 `value` 的最小正原根；不存在时返回 0 |

`Bits` 仅支持 32 或 64；接口为 C++17 `constexpr`，可用于运行期或编译期求值。

## 行为与边界

- 模数 0、1 或不存在原根时返回 0；原根仅存在于 `2`、`4`、奇质数幂 `p^k`、以及 `2p^k`（`p` 为奇质数）。
- 模数 2 返回 1，模数 4 返回 3；其余有效模数返回最小的正原根，因此输出确定。
- 覆盖对应位宽的完整无符号范围；函数不会分配堆内存。复杂的大整数在编译期求值时可能超过编译器的 constexpr 步数限制，可改为运行期调用或提高编译器的求值限制。

## 性能与实现要点

先使用定长缓冲的 Pollard-Rho 分解模数的奇数部分，判断是否为单一奇质数的幂；然后分解欧拉函数 `φ(value)`。依次检查互质候选数 `g`：当且仅当对 `φ(value)` 的每个不同质因数 `q` 都满足 `g^(φ(value)/q) != 1 (mod value)`，`g` 是原根。64 位模乘通过 `__uint128_t` 避免溢出；分解与候选遍历使用确定性顺序。

分解成本沿用 Pollard-Rho：合数 `n` 的期望约 O(n^(1/4)) 次模乘；另需为找到最小原根枚举候选（最坏可到 `value - 1`），每个互质候选最多进行 `ω(φ(value))` 次 O(log value) 模幂。最坏情况没有固定的毫秒保证，尤其 64 位半素数分解及较大最小原根可能耗时较长。
