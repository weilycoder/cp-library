# Montgomery 模整数

头文件：

- `weilycoder/number/modint.hpp`：共享的 Montgomery 实现与编译期模数版本 `static_modint`，以及别名 `modint` / `modint32` / `modint64`。
- `weilycoder/number/dynamic_modint.hpp`：运行时模数版本 `dynamic_modint<Bits, Id = 0>`，以及别名 `dynamic_modint32` / `dynamic_modint64`（均为 `Id = 0`）。它包含 `modint.hpp`，所以也会引入静态版本。

两个版本共用同一份实现，接口一致，区别只在于模数何时确定：

| | `static_modint` | `dynamic_modint` |
| --- | --- | --- |
| 模数 | 模板参数，编译期确定 | `set_mod` 在运行时设置 |
| 类型区分 | 每个模数是一种类型 | 每个 `<宽度, Id>` 是一种类型 |
| 常量表达式 | 除流读写外均可用 | 不可用 |
| 非法模数 | 编译期 `static_assert` | 断言版构建触发 `assert` |
| 别名 | `modint`、`modint32<Modulus>`、`modint64<Modulus>` | `dynamic_modint32`、`dynamic_modint64`（均为 `Id = 0`） |

原有的 `modint` 名称现在指向静态版本：`modint<Bits, Modulus>` 等价于 `static_modint<Bits, Modulus>`。两个头文件可以同时包含，互不冲突。

## 静态模数版本

```cpp
#include "weilycoder/number/modint.hpp"
#include <iostream>

using mint = modint32<998244353>; // 也可写 static_modint<32, 998244353> 或 modint<32, 998244353>

static_assert(mint(3).pow(5).value() == 243); // 编译期求值

int main() {
  constexpr mint inverse_of_three = mint(3).inv();
  mint a = 3, b = 5;
  std::cout << a * b + mint(1) << ' ' << inverse_of_three << '\n';
}
```

模数在编译期检查，不满足时直接编译失败：

- `Bits` 只能是 `32` 或 `64`。
- `Modulus > 1`。
- `Modulus` 为奇数（Montgomery 表示的要求）。
- `Modulus` 不超过 `max_modulus()`，即 `2^(Bits - 1) - 1`：32 位不超过 `2147483647`，64 位不超过 `9223372036854775807`。

## 运行时模数版本

```cpp
#include "weilycoder/number/dynamic_modint.hpp"
#include <iostream>

int main() {
  dynamic_modint32::set_mod(998244353);
  dynamic_modint32 a = 3, b = 5;
  std::cout << a * b + dynamic_modint32(1) << '\n';

  dynamic_modint64::set_mod(1000000007);
  dynamic_modint64 huge;
  std::cin >> huge;
  std::cout << huge << '\n';
}
```

- 使用前必须调用对应宽度的 `set_mod`。
- 每个宽度与 `Id` 的组合各自保存独立模数。
- 重新调用 `set_mod` 后，已有数值不再保证有效。
- 未设置模数就构造或使用对象属于未定义行为。
- 模数约束与静态版本相同；断言版构建中不满足会触发 `assert`。

### 多个模数共存

第二个模板参数 `Id`（默认 `0`）为每组运行时模数提供独立的静态状态，因此同一宽度可以同时使用多个模数不同的 `dynamic_modint`：

```cpp
#include "weilycoder/number/dynamic_modint.hpp"

using mint_a = dynamic_modint<32, 0>; // 等价于 dynamic_modint32
using mint_b = dynamic_modint<32, 1>;
using mint_c = dynamic_modint<64, 2>;

mint_a::set_mod(1000000007);
mint_b::set_mod(998244353);
mint_c::set_mod(1000000009);

mint_a x = 1; // 模 1000000007
mint_b y = 1; // 模 998244353
```

`Id` 不同的类型互不影响：给一个 `Id` 重新 `set_mod` 不会改变其他 `Id` 的模数和内部状态。`Id` 相同的同宽度类型仍是同一种类型，共享同一个模数。

## API

| 成员 | 说明 |
| --- | --- |
| `value_type` / `wide_value_type` | 模数宽度和双倍宽度的无符号类型 |
| `static void set_mod(std::uint64_t modulus)` | 设置该宽度与 `Id` 的模数；仅运行时版本，在静态版本上调用会编译失败 |
| `static constexpr std::uint64_t max_modulus()` | 允许的最大模数，即 `2^(Bits - 1) - 1` |
| `static value_type mod()` | 获取模数；静态版本为 `constexpr` |
| `modint(T value)` | 整型构造并规范化到 `[0, m)` |
| `value()` / `operator value_type()` | 返回普通表示中的 `[0, m)` 值 |
| `+= -= *= /=` | 模四则复合赋值 |
| `+a` / `-a` | 一元正负号 |
| `++` / `--`（前置、后置） | 模自增减 |
| `+ - * /` / `== !=` | 模运算和比较 |
| `pow(std::uint64_t exponent)` | 快速幂，复杂度为 O(log exponent) |
| `inv()` | 模逆元；仅在值与模数互质时有效 |
| `operator>>` / `operator<<` | 十进制读写 |

静态版本中除 `operator>>` / `operator<<` 外的成员都是 `constexpr`，因此可以在 `static_assert`、`constexpr` 变量和模板参数中使用。

## 混合整型运算

两个版本都同时支持整型到模整数的隐式构造，以及模整数到底层值的隐式转换。因此混合书写可能产生二义性（下例中的 `mint` 即上文定义的 `modint32<998244353>`）：

```cpp
mint a = 3;
a * mint(2);  // 推荐
a + mint(1);  // 推荐

dynamic_modint32 b = 4;
b * dynamic_modint32(2);  // 推荐
```

不要依赖二义性可能解析出的内置整型运算符。

## 输入输出

- 输入逐位累加取模，可接受超过 128 位的十进制整数。
- 输入可带可选 `+` / `-`；负数按数学余数规范化到 `[0, m)`。
- 没有数字时设置 `failbit`。
- 第一个非数字字符会停止读取，并留在流中。
- 输出使用普通值的十进制表示。

## 实现要点

两个版本共享 `detail::basic_modint<Bits, ModulusSource>`：四则运算、`pow`、`inv`、规范化与流读写都只实现一次，`ModulusSource` 只负责提供模数和三个 Montgomery 常数。`modint.hpp` 提供编译期来源 `detail::static_modulus`，`dynamic_modint.hpp` 提供运行时来源 `detail::dynamic_modulus`。

模数以 Montgomery 形式保存。乘法先计算双倍宽度乘积，再通过右移和取模完成约减。`pow` 使用二进制快速幂，`inv` 使用扩展欧几里得算法；`std::swap` 在 C++20 之前不是 `constexpr`，所以共享实现手工交换中间变量。

静态版本的来源全是 `static constexpr`：`-m^-1 mod 2^Bits`、`2^Bits mod m` 和 `2^(2*Bits) mod m` 在编译期用 Newton 迭代算出，因此整套接口可以用于常量表达式。模数是否合法同样在编译期检查，`static_modulus` 中的 `static_assert` 会在实例化 `basic_modint` 时触发。

运行时版本的来源按 `<Bits, Id>` 分别保存模数和 Montgomery 常数，所以不同 `Id` 的模数状态彼此独立；`set_mod` 用同一套 Newton 迭代在运行时计算这些常数。
