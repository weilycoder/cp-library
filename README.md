# cp-library

竞赛编程（competitive programming）用的 C++ 模板库：定宽整数、Montgomery 取模整数，以及把模板展开成可提交单文件的工具。

详细文档已按模块拆分：

- [定宽整数](docs/integer.md) — `uint<Bits>` / `sint<Bits>`
- [Montgomery 模整数](docs/modint.md) — `modint32` / `modint64`
- [素性判定](docs/number/primality.md) — `is_prime(uint<32/64>)`
- [单文件展开工具](docs/expand-includes.md) — `expand_includes.py`

环境要求：

- C++17
- GCC 或 Clang（依赖 `__int128_t` / `__uint128_t`）
- Python 3.8+（仅展开工具需要）

## 目录

```
.
├── docs/
│   ├── integer.md
│   ├── modint.md
│   └── expand-includes.md
├── weilycoder/number/
│   ├── integer.hpp
│   ├── modint.hpp
│   └── primality.hpp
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
#include "weilycoder/number/modint.hpp"
```

## 代码风格

```bash
clang-format -i weilycoder/number/*.hpp      # 按仓库自带的 .clang-format 格式化
clang-format --dry-run --Werror weilycoder/number/*.hpp   # 只检查
```
