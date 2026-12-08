# cp-library

竞赛编程（competitive programming）用的 C++ 模板库：定宽整数、Montgomery 取模整数，以及把模板展开成可提交单文件的工具。

## 特性

- **`weilycoder/number/integer.hpp`** — `uint<Bits>` / `sint<Bits>`（8/16/32/64/128 位）。给 `__int128` 这类没有流运算符的类型补上十进制读写，越界输入置 `failbit` 而不是静默回绕。
- **`weilycoder/number/modint.hpp`** — 基于 Montgomery 乘法的 `modint32` / `modint64`：加减乘（含约减）常数时间，除法走逆元、`inv` 为 O(log m)，`pow` 为 O(log e)。输入支持任意长十进制（逐位取模）。
- **`expand_includes.py`** — 把引号 `#include` 递归展开为单文件，方便直接提交到评测。
- **`.clang-format`** — 统一代码风格。

## 目录

```
.
├── weilycoder/number/integer.hpp   # uint<Bits> / sint<Bits>
├── weilycoder/number/modint.hpp    # modint32 / modint64
├── expand_includes.py              # 单文件展开工具
├── .clang-format                   # 代码风格
└── README.md
```

## 环境要求

- **C++17**（`if constexpr`、`inline` 变量、`string_view`）
- GCC 或 Clang（依赖 `__int128_t` / `__uint128_t` 扩展）
- Python 3.8+（仅 `expand_includes.py` 需要）

## 单文件提交

模板放在子目录里，而评测只接受一个源文件，用 `expand_includes.py` 展开：

```bash
# main.cpp 里写 #include "weilycoder/number/modint.hpp"（路径相对库根目录）
python expand_includes.py main.cpp -o submit.cpp
g++ -std=c++17 -O2 submit.cpp
```

- 每条引号 include 最多展开一次，重复的会被删掉；`<bits/stdc++.h>` 之类尖括号 include 原样保留。
- 头文件自带 include guard，两个头文件同时展开也不会重复定义。
- 也可以写 `#include "modint.hpp"`，再用 `-I` 指定库目录：

  ```bash
  python expand_includes.py main.cpp -I weilycoder/number -o submit.cpp
  ```

`python expand_includes.py --help` 可查看全部参数。

## 使用示例

### 定宽整数

```cpp
#include "weilycoder/number/integer.hpp"
#include <iostream>

int main() {
  uint<128> a, b;
  std::cin >> a >> b;                  // 0 ~ 2^128-1，越界置 failbit

  uint<128> sum = a + b;               // 运算按底层类型进行
  std::cout << sum << '\n';            // 直接输出，无需转换成 long long

  sint<128> x;
  if (std::cin >> x) std::cout << x << '\n';   // 支持负数，最小 -2^127
}
```

因为 `__int128` 没有 `operator<<`，表达式结果要先包回 `uint<Bits>` / `sint<Bits>` 才能输出：

```cpp
std::cout << a + b;            // 编译错误：结果是 __uint128_t，没有对应的 operator<<
uint<128> sum = a + b;
std::cout << sum;              // OK
```

### modint

```cpp
#include "weilycoder/number/modint.hpp"
#include <iostream>

int main() {
  modint32::set_mod(998244353);          // 每个宽度各自一份模数，使用前必须设置
  modint32 a = 3, b = 5;

  modint32 c = a * b + modint32(1);      // 与内置整型混合运算需显式构造，见下文
  std::cout << c << ' ' << a.pow(1000000000) << ' ' << (a / b) << '\n';
  std::cout << (a * b.inv()) << '\n';    // 与 a / b 相同

  modint64::set_mod(1000000007);
  modint64 huge;
  std::cin >> huge;                      // 100 位以上的十进制也能直接读入
  std::cout << huge << '\n';
}
```

> **与内置整型混合运算**：`modint` 同时有「整型 → `modint` 的隐式构造」和「`modint` → `value_type` 的隐式转换」，所以 `a * 2`、`a + 1` 这类写法会与内置运算符产生二义性。显式构造一侧即可：`a * modint32(2)`、`a + modint32(1)`。

## API

### `uint<Bits>` / `sint<Bits>`（`Bits` ∈ {8, 16, 32, 64, 128}）

| 成员 | 说明 |
| --- | --- |
| `value_type` | 底层类型（`std::uint32_t`、`__uint128_t` 等） |
| `integer(value_type value = 0)` | 构造，隐式转换，可用于常量表达式 |
| `integer(integer<OtherBits, IsSigned>)` | 宽度转换（同符号），按底层类型截断 |
| `operator value_type()` / `value()` | 取出底层值 |
| `+= -= *= /= %= &= \|= ^= <<= >>=` | 复合赋值；算术/位运算右操作数为 `value_type`，移位为 `int` |
| `++` / `--`（前置、后置） | |
| `operator>>` / `operator<<` | 十进制读写；`failbit` 表示越界或非法输入 |

### `modint<Bits>`（`Bits` ∈ {32, 64}）

| 成员 | 说明 |
| --- | --- |
| `value_type` / `wide_value_type` | 模数宽度 / 双倍宽度的无符号类型（`uint32_t` + `uint64_t`，或 `uint64_t` + `__uint128_t`） |
| `static void set_mod(std::uint64_t modulus)` | 设置模数：必须是奇数且 `m ≤ 2^(Bits-1)-1`（32 位最大 2147483647，64 位最大 9223372036854775807）；每个宽度独立 |
| `static value_type mod()` | 当前模数 |
| `modint(T value)` | 整型构造；负数、超出模数的输入按模规范化 |
| `value()` / `operator value_type()` | 还原成 `[0, m)` 内的普通值 |
| `+= -= *= /=`、`+a`、`-a`、`++` / `--` | 四则运算与自增减 |
| `modint pow(std::uint64_t exponent)` | 快速幂 |
| `modint inv()` | 模逆元，要求 `gcd(value, m) = 1` |
| `operator>>` / `operator<<` | 十进制读写；输入逐位取模，支持任意长与负数 |

## 行为约定

- **整数解析**：跳过前导空白，可选 `+` / `-`，从第一个非数字字符处停止（`"123abc"` 读成 `123`，剩余部分留在流里）；没有任何数字则置 `failbit`。
- **越界**：超出目标类型的取值范围（含 `-2^127` 之外）一律置 `failbit`，不会静默回绕；无符号类型读入负数则按 `2^Bits` 回绕（`uint<32>` 读 `"-1"` 得到 `4294967295`）。
- **输出**：十进制，先写栈上缓冲再一次性插入，不受堆分配影响，并遵守 `setw` / `setfill` / `left`。
- **modint 输入**：逐位累加取模，所以位数远超 128 位的十进制也能读入；负数按数学余数规范化到 `[0, m)`。
- **modint 约束**：模数必须是奇数且 `≤ 2^(Bits-1)-1`（保证 `2m < 2^Bits`）；未 `set_mod` 就使用属于未定义行为；重新 `set_mod` 后旧值失效。

## 实现要点

- `integer`：底层定宽类型的薄封装，唯一目的就是让 `__int128` 这类类型也能定义流运算符。解析用 `streambuf` 直读，范围检查用预计算的 `limit / 10` 与 `limit % 10`，过程中不做 128 位除法；输出用栈上缓冲，无堆分配。
- `modint`：Montgomery 表示，`R = 2^Bits`，模逆用 Newton 迭代得到 `-m^{-1} mod 2^Bits`，一次乘法是「`2*Bits` 位乘加 + 右移」；`inv` 用扩展欧几里得，只在系数上用 `2*Bits` 位有符号整数。

## 代码风格

```bash
clang-format -i weilycoder/number/*.hpp      # 按仓库自带的 .clang-format 格式化
clang-format --dry-run --Werror weilycoder/number/*.hpp   # 只检查
```
