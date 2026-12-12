# 单文件展开工具

脚本：`expand_includes.py`

该工具递归展开 C++ 源文件中的引号 `#include`，便于将库模板提交到评测平台。

尖括号 include（如 `<bits/stdc++.h>`）不会被展开。每个被包含文件最多插入一次；重复 include 会被删除。

## 基本用法

```bash
python expand_includes.py main.cpp -o submit.cpp
g++ -std=c++17 -O2 submit.cpp
```

默认把脚本所在目录作为库根目录。以下写法适合直接引用仓库中的头文件：

```cpp
#include "weilycoder/number/modint.hpp"
```

如果源文件通过短文件名引用头文件，可以指定库目录：

```bash
python expand_includes.py main.cpp -I weilycoder/number -o submit.cpp
```

此时可在源文件中使用：

```cpp
#include "modint.hpp"
```

## 参数

```text
usage: expand_includes.py [-h] [-I DIR] [-o OUTPUT] source
```

| 参数 | 说明 |
| --- | --- |
| `source` | 要展开的 C++ 源文件 |
| `-I DIR`, `--library-dir DIR` | 引号 include 的库根目录；默认是脚本所在目录 |
| `-o OUTPUT`, `--output OUTPUT` | 输出文件；省略时写到标准输出 |
| `-h`, `--help` | 显示帮助 |

## 展开规则

- 引号 include 相对于包含该 include 的文件查找。
- 如果相对路径未找到，再相对于库根目录查找。
- 同一路径只展开一次。
- 重复引用会被删除，而不是重复插入。
- 展开头文件时，会移除包围整个文件的 `#ifndef` / `#define` / `#endif` 防重包含宏；文件内其他条件编译指令会保留。
- 脚本只识别形如 `#include "path.hpp"` 的引号 include。
- 找不到文件时退出码为 1，并打印包含源文件名和行号的错误。

## 示例

```cpp
// main.cpp
#include "weilycoder/number/modint.hpp"
#include "weilycoder/number/modint.hpp"
#include <bits/stdc++.h>

int main() {}
```

上例第二个 `modint.hpp` 会被删除；尖括号 include 保持不变。
