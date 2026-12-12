# 定宽整数

头文件：`weilycoder/number/integer.hpp`

为不提供标准流运算符的定宽整数提供十进制输入输出：

- `uintn<Bits>`：无符号整数，`Bits ∈ {8, 16, 32, 64, 128}`
- `sintn<Bits>`：有符号整数，`Bits ∈ {8, 16, 32, 64, 128}`

名称分别以 `uintn` 和 `sintn` 开头，区分无符号和有符号整数；末尾的 `n` 表示由模板参数指定的位宽，同时避免与 Linux 头文件中的全局 `uint` 名称冲突。

## 使用示例

```cpp
#include "weilycoder/number/integer.hpp"
#include <iostream>

int main() {
  uintn<128> a, b;
  std::cin >> a >> b;

  uintn<128> sum = a + b;
  std::cout << sum << '\n';

  sintn<128> x;
  if (std::cin >> x) std::cout << x << '\n';
}
```

表达式的结果仍可能是底层整数类型，因此应先保存或转换为封装类型再输出：

```cpp
std::cout << a + b;       // 编译错误
uintn<128> sum = a + b;
std::cout << sum;         // OK
```

## API

| 成员 | 说明 |
| --- | --- |
| `value_type` | 底层定宽类型，例如 `std::uint32_t` 或 `__uint128_t` |
| `integer(value_type value = 0)` | 构造；支持隐式转换和常量表达式 |
| `integer(integer<OtherBits, IsSigned>)` | 同符号的宽度转换，按底层类型截断 |
| `operator value_type()` / `value()` | 获取底层值 |
| `+= -= *= /= %= &= \|= ^= <<= >>=` | 复合赋值；算术和位运算右操作数为 `value_type`，移位右操作数为 `int` |
| `++` / `--`（前置、后置） | 自增和自减 |
| `operator>>` / `operator<<` | 十进制读写 |

复合赋值时可以混用封装类型和相应的底层类型。封装类型不重载普通二元运算符；算术表达式会落回底层类型。

## 输入行为

- 跳过前导空白。
- 可选 `+` 或 `-`。
- 在第一个非数字字符处停止。例如 `"123abc"` 读入 `123`，剩余字符留在流中。
- 没有数字时设置 `failbit`。
- 越界时设置 `failbit`，不会静默回绕。
- 无符号类型读取负数时按 `2^Bits` 回绕。例如 `uintn<32>` 读取 `"-1"` 得到 `4294967295`。
- 有符号类型可读取 `-2^(Bits-1)`，但不能读取低于该下限的值。

## 输出行为

- 使用十进制。
- 使用栈上缓冲区，读入位数较大的值时也不依赖堆分配。
- 遵循流的宽度、填充字符和对齐格式（`setw`、`setfill`、`left` 等）。

## 实现要点

定宽整数是底层定宽类型的薄封装。解析直接操作 `streambuf`，并用预计算的 `limit / 10` 与 `limit % 10` 检查溢出；输出则从栈上缓冲区一次写入流。
