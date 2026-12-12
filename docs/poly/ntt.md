# 数论变换（NTT）

头文件：`weilycoder/poly/ntt.hpp`

```cpp
#include "weilycoder/poly/ntt.hpp"
#include <cstdint>
#include <vector>

int main() {
  std::vector<uint32_t> a{1, 2, 0, 0};
  ntt<998244353>(a);
  intt<998244353>(a);
  return a != std::vector<uint32_t>{1, 2, 0, 0};
}
```

| API | 说明 |
| --- | --- |
| `ntt<mod, root, montgomery_input>(a)` | 原地正向变换；`root` 默认由 `primitive_root<32>(mod)` 求出。 |
| `intt<mod, root, montgomery_input>(a)` | 原地逆变换。 |

`mod` 必须是适合 NTT 的奇素数，且 `1 < mod <= 2^31 - 1`；`root` 必须是其原根（始终以普通模剩余值传入）。输入长度必须为非零的 2 的幂、整除 `mod - 1`，且每个系数都在 `[0, mod)`；不满足长度或系数前提时触发断言。长度为 1 时正逆变换均保持原值。

`montgomery_input` 默认为 `false`：输入和输出均为普通模剩余值，点值乘法仍需由调用方按普通模数计算。设为 `true` 时，输入**已经编码**为该模数的 Montgomery 剩余值，输出也保持在 Montgomery 域内，可使用同一 `montgomery_context<32>` 的 `mul` 做点值乘法。例如：

```cpp
constexpr montgomery_context<32> ctx(998244353);
std::vector<uint32_t> a{ctx.encode(1), ctx.encode(2), ctx.encode(0), ctx.encode(0)};
ntt<998244353, 3, true>(a);
intt<998244353, 3, true>(a); // a 仍处于 Montgomery 域
```

内部使用 `montgomery_context<32>`：普通剩余值在变换前编码、返回前解码；`montgomery_input == true` 时跳过这两步。蝶形、旋转因子幂运算和逆变换归一化始终在 Montgomery 域内。每次变换的时间复杂度为 `O(n log n)`，额外空间为 `O(1)`（不含原根计算）；长度不整除 `mod - 1` 或错误的原根不保证有意义的结果。
