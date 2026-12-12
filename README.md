# cp-library

竞赛编程（competitive programming）用的 C++ 模板库：定宽整数、Montgomery 取模整数（编译期模数与运行时模数两版）、素性判定、Pollard-Rho 质因数分解（运行期与编译期两个头文件）与编译期可求值的原根算法、Montgomery 数论变换（NTT），以及把模板展开成可提交单文件的工具。

详细文档已按模块拆分：

- [定宽整数](docs/number/integer.md) — `uintn<Bits>` / `sintn<Bits>`
- [Montgomery 模整数](docs/number/modint.md) — `static_modint` / `dynamic_modint`
- [素性判定](docs/number/primality.md) — `is_prime(uintn<32/64>)`（`constexpr`）
- [质因数分解（Pollard-Rho）](docs/number/pollard_rho.md) — `factorize` / `prime_factors`
- [编译期质因数分解](docs/number/pollard_rho_static.md) — `factorize_static` / `prime_factors_static`
- [原根](docs/number/primitive_root.md) — `primitive_root(uintn<32/64>)`（`constexpr`）
- [数论变换（NTT）](docs/poly/ntt.md) — `ntt<mod>` / `intt<mod>`
- [单文件展开工具](docs/expand-includes.md) — `expand_includes.py`

环境要求：

- C++17
- GCC 或 Clang（依赖 `__int128_t` / `__uint128_t`）
- Python 3.8+（仅展开工具需要）

## 目录

```
.
├── docs/
│   ├── expand-includes.md
│   ├── number/
│   │   ├── integer.md
│   │   ├── modint.md
│   │   ├── pollard_rho.md
│   │   ├── pollard_rho_static.md
│   │   ├── primality.md
│   │   └── primitive_root.md
│   └── poly/
│       └── ntt.md
├── weilycoder/
│   ├── ds/
│   │   └── fenwick.hpp
│   ├── number/
│   │   ├── dynamic_modint.hpp
│   │   ├── integer.hpp
│   │   ├── modint.hpp
│   │   ├── pollard_rho.hpp
│   │   ├── pollard_rho_static.hpp
│   │   ├── primality.hpp
│   │   └── primitive_root.hpp
│   └── poly/
│       └── ntt.hpp
├── expand_includes.py
├── .clang-format
└── README.md
```

## 快速开始

```bash
python expand_includes.py main.cpp -o submit.cpp
g++ -std=c++17 -O2 submit.cpp
```

`main.cpp` 中可引用：

```cpp
#include "weilycoder/number/integer.hpp"
#include "weilycoder/number/modint.hpp"              // static_modint / modint32 / modint64
#include "weilycoder/number/dynamic_modint.hpp"      // dynamic_modint<Bits, Id = 0> / dynamic_modint32 / dynamic_modint64
#include "weilycoder/number/primality.hpp"           // is_prime(uintn<32/64>, constexpr)
#include "weilycoder/number/pollard_rho.hpp"         // factorize / prime_factors
#include "weilycoder/number/pollard_rho_static.hpp"  // factorize_static / prime_factors_static
#include "weilycoder/number/primitive_root.hpp"      // primitive_root(uintn<32/64>, constexpr)
#include "weilycoder/poly/ntt.hpp"                   // ntt<mod> / intt<mod>
```

## 代码风格

```bash
clang-format -i weilycoder/number/*.hpp      # 按仓库自带的 .clang-format 格式化
clang-format --dry-run --Werror weilycoder/number/*.hpp   # 只检查
```
