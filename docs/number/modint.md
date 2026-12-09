# Montgomery 模整数

头文件：`weilycoder/number/modint.hpp`

`modint32` 和 `modint64` 基于 Montgomery 表示执行模运算：

- `modint32`：32 位模数和无符号值，双倍宽度为 64 位。
- `modint64`：64 位模数和无符号值，双倍宽度为 128 位。

## 使用示例

```cpp
#include "weilycoder/number/modint.hpp"
#include <iostream>

int main() {
  modint32::set_mod(998244353);
  modint32 a = 3, b = 5;

  modint32 c = a * b + modint32(1);
  std::cout << c << ' ' << a.pow(1000000000) << ' ' << (a / b) << '\n';

  modint64::set_mod(1000000007);
  modint64 huge;
  std::cin >> huge;
  std::cout << huge << '\n';
}
```

## 模数约束

使用前必须调用对应宽度的 `set_mod`：

```cpp
modint32::set_mod(998244353);
modint64::set_mod(1000000007);
```

- 模数必须大于 1。
- 模数必须为奇数。
- `modint32` 模数不超过 `2147483647`。
- `modint64` 模数不超过 `9223372036854775807`。
- 两个宽度各自保存独立模数。
- 重新调用 `set_mod` 后，已有数值不再保证有效。
- 未设置模数就使用或读取对象属于未定义行为。

断言版构建中不满足约束会触发 `assert`。

## API

| 成员 | 说明 |
| --- | --- |
| `value_type` / `wide_value_type` | 模数宽度和双倍宽度的无符号类型 |
| `static void set_mod(std::uint64_t modulus)` | 设置当前宽度的模数 |
| `static value_type mod()` | 获取当前模数 |
| `modint(T value)` | 整型构造并规范化到 `[0, m)` |
| `value()` / `operator value_type()` | 返回普通表示中的 `[0, m)` 值 |
| `+= -= *= /=` | 模四则复合赋值 |
| `+a` / `-a` | 一元正负号 |
| `++` / `--`（前置、后置） | 模自增减 |
| `+ - * /` / `== !=` | 模运算和比较 |
| `pow(std::uint64_t exponent)` | 快速幂，复杂度为 O(log exponent) |
| `inv()` | 模逆元；仅在值与模数互质时有效 |
| `operator>>` / `operator<<` | 十进制读写 |

## 混合整型运算

`modint` 同时支持整型到 `modint` 的隐式构造，以及 `modint` 到底层值的隐式转换。因此混合书写可能产生二义性：

```cpp
a * modint32(2);  // 推荐
a + modint32(1);  // 推荐
```

不要依赖二义性可能解析出的内置整型运算符。

## 输入输出

- 输入逐位累加取模，可接受超过 128 位的十进制整数。
- 输入可带可选 `+` / `-`；负数按数学余数规范化到 `[0, m)`。
- 没有数字时设置 `failbit`。
- 第一个非数字字符会停止读取，并留在流中。
- 输出使用普通值的十进制表示。

## 实现要点

模数以 Montgomery 形式保存。乘法先计算双倍宽度乘积，再通过右移和取模完成约减。`set_mod` 使用 Newton 迭代计算 `-m^-1 mod 2^Bits`，`pow` 使用二进制快速幂，`inv` 使用扩展欧几里得算法。
