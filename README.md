## 性能

Release /O2 构建，每组解析 10 次取平均：

| 内容类型 | 实际大小 | 无内存池 | 内存池 | 提升 |
|---|---|---|---|---|
| fragment（密集小对象） | 0.20~6.5 MB | 2.4~73.5 ms | 1.8~60.5 ms | **1.13~1.32x** |
| stringy（2000字符长字符串） | 3.8~123 MB | 8.1~290.5 ms | 7.2~269.6 ms | ~1.0x |

![benchmark](docs/benchmark.svg)

> 解读：内存池加速的是"节点分配"——fragment 型节点密集，每节点省一次
> malloc，收益 1.1~1.3x；stringy 型瓶颈在长字符串的分配与拷贝，池不
> 覆盖该路径，收益趋近 1，符合设计预期。

## 测试

- JSONTestSuite 标准符合性：283/283（含强制内存池路径回归）
- Round-trip 一致性：95/95
- AddressSanitizer：全量测试零报告
- Fuzz：20000 例随机变异输入，0 crash 0 hang（ASan 构建）