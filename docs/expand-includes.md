# 单文件展开工具

脚本：`expand_includes.py`

该工具递归展开 C++ 源文件中的引号 `#include`，便于将库模板提交到评测平台。

尖括号 include（如 `<bits/stdc++.h>`）不会被展开。每个被包含文件最多插入一次；重复 include 会被删除。

展开完成后，所有顶层 `#include` 会被移动到文件开头，排序并去重；该行为默认开启，可用 `--no-sort-includes` 关闭。
生成代码的第一行会标注 `Source repository`，并附上本仓库的链接。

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
usage: expand_includes.py [-h] [-I DIR] [-o OUTPUT] [--no-sort-includes]
                          source
```

| 参数 | 说明 |
| --- | --- |
| `source` | 要展开的 C++ 源文件 |
| `-I DIR`, `--library-dir DIR` | 引号 include 的库根目录；默认是脚本所在目录 |
| `-o OUTPUT`, `--output OUTPUT` | 输出文件；省略时写到标准输出 |
| `--no-sort-includes` | 保留 include 在展开后出现的原位置（默认会移到文件开头并排序去重） |
| `-h`, `--help` | 显示帮助 |

## 展开规则

- 引号 include 相对于包含该 include 的文件查找。
- 如果相对路径未找到，再相对于库根目录查找。
- 同一路径只展开一次。
- 重复引用会被删除，而不是重复插入。
- 展开头文件时，会移除包围整个文件的 `#ifndef` / `#define` / `#endif` 防重包含宏；文件内其他条件编译指令会保留。
- 脚本只识别形如 `#include "path.hpp"` 的引号 include。
- 找不到文件时退出码为 1，并打印包含源文件名和行号的错误。

## include 整理

默认情况下，展开并去重后的所有 `#include` 会被移动到文件开头：

- 尖括号 include 排在前，引号 include 排在后；同类按头文件名升序排列。
- 完全相同的 include 只保留一条，保留第一次出现的写法（例如行尾注释）。
- 位于 `#if` / `#ifdef` / `#ifndef` 等条件编译块内的 include 保持在原位置，以免破坏条件判断。
- include 块与后续代码之间保留一个空行；文件开头的多余空行会被删除。

使用 `--no-sort-includes` 可以关闭该整理，include 会留在展开后出现的位置。

## 示例

```cpp
// main.cpp
#include <vector>
#include "weilycoder/number/modint.hpp"
#include "weilycoder/number/modint.hpp"
#include <bits/stdc++.h>

int main() {}
```

上例第二个 `modint.hpp` 会被删除；展开完成后文件开头为（省略展开出的模板代码）：

```cpp
// Source repository: https://github.com/weilycoder/cp-library
#include <bits/stdc++.h>
#include <cassert>
#include <cstdint>
#include <istream>
#include <ostream>
#include <streambuf>
#include <string_view>
#include <type_traits>
#include <vector>

int main() {}
```
