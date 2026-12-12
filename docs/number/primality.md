# 素性判定

头文件：`weilycoder/number/primality.hpp`

`is_prime(uintn<Bits>)` 使用确定性 Miller–Rabin 判定无符号整数是否为素数，支持 `Bits` 为 32 或 64，并覆盖对应位宽的完整取值范围。函数是 `constexpr`，可以在编译期使用。

```cpp
#include "weilycoder/number/primality.hpp"

uintn<32> small = 4294967291u;
uintn<64> large = 18446744073709551557ull;
bool small_is_prime = is_prime(small);
bool large_is_prime = is_prime(large);

static_assert(is_prime(uintn<64>(18446744073709551557ull)));
static_assert(!is_prime(uintn<64>(18446744073709551615ull)));
```

小于 2 的数返回 `false`。模乘使用双倍位宽的无符号整数，因此 64 位输入的乘积不会在取模前溢出；Miller–Rabin 使用适用于完整 64 位无符号范围的确定性见证集。
