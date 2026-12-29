# cpp-cjson

一个用 C++20 手写的 JSON 库，四层架构：**DOM 解析 / SAX 流式解析 / 内存池 / Schema 校验**。

## 特性

- **DOM 解析 + 序列化**：`parse` 建树，`to_string` / `to_string_pretty` 输出（pretty / minify）
- **SAX 流式解析**：不建树、边解析边回调，适合大文件，比 DOM 快约 2 倍
- **内存池**：大 JSON 节点统一从内存池分配，减少 `malloc` 次数，性能提升 1.1~1.3 倍
- **Schema 校验**：支持 `type` / `required` / `properties` / `minimum` / `items` / `maxLength`
- **int64 整数保真**：整数走 `int64_t` 无损解析，`9007199254740993` 不塌成浮点
- **Unicode 正确**：`maxLength` 按码点计数（中文算 1 个字符），非字节数

## 快速开始

```bash
git clone https://github.com/666937/cpp-cjson.git
cd cpp-cjson
cmake --preset vs-debug          # Windows / MSVC
cmake --build build/debug --config Debug
```

Linux / GCC：

```bash
cmake -S . -B build
cmake --build build
```

## 用法（jsoncli）

```bash
jsoncli <文件> --pretty                    # 美化打印
jsoncli <文件> --minify                    # 压缩成一行
jsoncli --validate <schema> <数据文件>      # 校验数据
jsoncli --help                             # 帮助
```

退出码：`0` 成功 / `1` 用法错误 / `2` 无法打开文件 / `3` 解析失败 / `4` 数据不符合 schema。

## 目录结构

| 文件 | 作用 |
|---|---|
| `src/myminjson.h` / `.cpp` | 核心：DOM 解析、序列化、数字解析 |
| `src/sax.h` | SAX 回调接口（纯虚接口 + 模板适配器） |
| `src/memorypool.h` / `.cpp` | 内存池（Block 链表，支持 reset） |
| `src/validate.h` / `.cpp` | Schema 校验器（递归下降校验） |
| `test/cli.cpp` | 命令行工具 |
| `test/bench.cpp` / `sax_bench.cpp` | 性能基准测试（DOM / SAX） |
| `test/sax_text.cpp` | SAX 正确性测试 |
| `test/roundtrip.cpp` | 往返一致性测试 |
| `test/reset_test.cpp` | 内存池 reset 边界测试 |
| `test/runner.cpp` | JSONTestSuite 标准符合性测试 |

## 性能

Release /O2 构建，每组解析 10 次取平均：

| 内容类型 | 实际大小 | 无内存池 | 内存池 | 提升 |
|---|---|---|---|---|
| fragment（密集小对象） | 0.20~6.5 MB | 2.4~73.5 ms | 1.8~60.5 ms | **1.13~1.32x** |
| stringy（2000字符长字符串） | 3.8~123 MB | 8.1~290.5 ms | 7.2~269.6 ms | ~1.0x |

![benchmark](docs/benchmark.svg)

> 解读：内存池加速的是"节点分配"——fragment 型节点密集，每节点省一次 malloc，收益 1.1~1.3x；stringy 型瓶颈在长字符串的分配与拷贝，池不覆盖该路径，收益趋近 1，符合设计预期。

DOM vs SAX（7.46 MB，50 次）：

| 模式 | 平均耗时 |
|---|---|
| DOM | 75.45 ms |
| SAX | 35.89 ms |

> SAX 不建树，快约 2 倍。

### Benchmark 环境

- 机器：联想笔记本，Intel Core Ultra 处理器，32 GB 内存
- 系统：Windows 11
- 编译器：MSVC 14.44（Visual Studio 2022 17.14），`/O2`
- 数据：7.46 MB 的 `big.json`（由 `gen_bench.py` 生成）
- 方法：每组 50 次取平均

复现命令：

```bash
cmake --preset vs-release
cmake --build build/release --config Release
build/release/bin/Release/jsonbench.exe build/big.json 50   # DOM
build/release/bin/Release/sax_bench.exe build/big.json 50   # SAX
```

## 测试

- JSONTestSuite 标准符合性：283/283（含强制内存池路径回归）
- Round-trip 一致性：95/95
- SAX 正确性：9/9
- 内存池 reset 边界：3/3
- AddressSanitizer：全量测试零报告
- Fuzz：20000 例随机变异输入，0 crash 0 hang（ASan 构建）
