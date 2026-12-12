# AGENTS.md

本文件面向在本仓库中工作的 AI 编程代理，人类贡献者也可以参考。它只记录从仓库本身看不出来的约定，通用 C++ 知识不再赘述。

## 仓库定位

- 竞赛编程用的 C++17 模板库，纯头文件，没有构建系统、测试框架和 CI。
- 设计目标：代码短、依赖少（仅标准库与 GCC/Clang 的 `__int128`）、行为确定、文档完整。
- 头文件位于 `weilycoder/<模块>/`，中文文档位于 `docs/<模块>/`，`README.md` 是文档入口。

## 换行与编码

- 本项目所有文件一律使用 **LF（Unix）换行**，不使用 CRLF。
- 新建、编辑、复制粘贴或由脚本生成的文件都要保持 LF；Windows 上的编辑器、IDE 和脚本常常默认写 CRLF，要特别注意。
- `.clang-format` 已设置 `LineEnding: DeriveLF`，但格式化工具之外的操作（编辑器保存、脚本输出、从网页复制）仍可能引入 CRLF。
- 提交前确认改动文件不含 CR：`git diff --check` 能发现行尾问题，也可以按字节查找 `0x0D`；一旦发现 CRLF，先整体转换为 LF 再提交，不要提交只改换行的大 diff。
- 该规则适用于 C++ 头文件、Markdown 文档、Python 脚本和配置文件。

## 常用命令

```bash
# 编译并运行临时验证程序（仓库根目录）
g++ -std=c++17 -O2 -Wall -Wextra -Wconversion -Werror -I. check.cpp -o check.exe
./check.exe

# 格式化检查 / 自动格式化
clang-format --dry-run --Werror weilycoder/number/foo.hpp
clang-format -i weilycoder/number/foo.hpp

# 展开成可提交单文件并编译
python expand_includes.py main.cpp -o submit.cpp
g++ -std=c++17 -O2 submit.cpp
```

- 不要引入 CMake、测试框架、第三方依赖或 CI 配置，除非任务明确要求。
- `*.exe`、`__pycache__/` 与所有 `.*/` 目录已被 `.gitignore` 忽略；临时文件放 `.tmp/` 或结束前删除，保持 `git status` 干净。

## 目录与新增模块

- 头文件：`weilycoder/<模块>/<名称>.hpp`；文档：`docs/<模块>/<名称>.md`。
- 新增模块必须同步修改 `README.md` 的四处：简介段落、模块列表、目录树、快速开始的 include 示例。
- 一个头文件对应一篇文档。文档用中文，代码注释用英文。

## 头文件规范

- 自包含：只 include 自己用到的头文件，新头文件必须能单独编译。
- 包装宏：`WEILYCODER_<目录>_<名称>_HPP`，末行写 `#endif // WEILYCODER_<目录>_<名称>_HPP`。
- include 顺序：先本地引号头文件，再尖括号头文件，各自按字母序（由 `.clang-format` 的 IncludeCategories 排序）。
- 缩进 2 空格、列宽 140、Attach 大括号；提交前对改动文件运行 clang-format。
- 仅使用 C++17：不要用 C++20 特性（constexpr `std::swap`、concepts、`<bit>` 等），需要时手写循环或辅助函数。
- 模板参数 `Bits` 只支持 32/64 时写 `static_assert`，底层类型取 `detail::integer_types<Bits>::unsigned_type`（有符号时再加 `signed_type`）。
- 内部实现放 `namespace detail`，函数名加模块前缀（如 `primality_*`、`pollard_rho_*`），避免与未来模块重名。
- 64 位模乘使用双倍位宽整数（`__uint128_t`），不要退化成防溢出的逐位加法/乘法。
- 优先 `constexpr`、栈上缓冲、无堆分配。需要随机性时使用确定性重试序列（如 Pollard-Rho 递增常数 `c`），不要用时间或随机设备播种，保证同一输入结果可复现。
- 注释解释“为什么”和前提条件；边界行为和失败语义写进文档。

## 算法模块约定

- 公开函数放在全局命名空间，风格与既有接口一致：参数用 `uintn<Bits>`，用 `static_assert` 限制位宽，边界情况显式定义（例如小于 2 返回空）。
- 复杂度与最坏输入写进文档；能构造最坏情况（如 64 位半素数）就实测一次耗时。
- 文档结构：标题 → 头文件路径 → 可编译示例 → API 表 → 行为与边界 → 性能与实现要点。
- 示例必须能直接复制编译（带 include），API 表使用 `| --- | --- |`。

## 验证流程

仓库没有 CI，正确性靠自测。完成任务前至少做到：

1. 用 `g++` 和 `clang++` 分别以 `-std=c++17 -O2 -Wall -Wextra -Wconversion -Werror -I.` 编译新代码与示例。
2. 写临时测试程序验证：小范围穷举并与朴素实现/筛法对比；检查边界值（0/1、类型最大值、`2^64-1`、最大质数、平方数、半素数等）；用随机数据验证不变量（如因子乘积回代、排序、素性）；必要时测量最坏情况耗时。
3. 用 `expand_includes.py` 把引用新头文件的示例展开成单文件，再编译运行一次，确认展开后仍可用。
4. 对改动文件运行 `clang-format --dry-run --Werror`。
5. 检查换行：改动文件全部为 LF，没有 CRLF（`git diff --check` 或按字节查找 `0x0D`）。
6. 删除临时测试与产物，确认 `git status` 只有预期的改动。

## 提交规范

- Conventional Commits：`feat:`、`fix:`、`docs:`、`refactor:`，英文小写祈使句，一次提交只做一件事。
- 不要顺手格式化或重排无关文件。较新的 clang-format 可能对既有文件报告格式差异（如 `dynamic_modint.hpp`），确认与本任务无关后保持原样。

## 已知陷阱

- `uintn<Bits>` / `sintn<Bits>` 的二元运算会退化为底层类型，输出前要存回封装类型（见 `docs/number/integer.md`）。
- `static_modint` 与 `dynamic_modint` 共用 `detail::basic_modint`，改接口要同时更新 `docs/number/modint.md` 和两版的测试。
- `expand_includes.py` 只识别引号 include，并依赖标准形式的外层 include guard 来剥离；改 guard 形式前先确认工具仍能处理。
- 32 位和 64 位路径都要测，`Bits == 32` 的分支容易漏。
- 改行为必须同步更新文档与 README，实现、注释、文档三者保持一致。
