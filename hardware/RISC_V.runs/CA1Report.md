# 自定义 RISC-V 向量 / 矩阵扩展项目最终报告

作者：Peng Kehan、Xu Enming

最后更新：2026/04/07

## 1. 项目目标与最终范围

本项目围绕本地教学用 `RV` Verilog 核，完成了一套面向边缘机器学习与小规模信号处理的自定义 RISC-V 扩展。最终成果不是完整 RVV 替代方案，也不是完整复刻 `pulp-platform/quadrilatero` 全部 SoC 接口，而是一个已经打通 RTL、软件封装、测试程序、QEMU 补丁和系统级运行验证的原型系统。

当前项目的最终实现分为两类指令：

- `CUSTOM-0` 轻量级 packed-vector 指令
- `CUSTOM-1` 矩阵 / 脉动阵列指令

目标工作负载包括：

- 4 路 `int8` 打包值运算
- 3-tap 点积 / 卷积窗口运算
- `4x4` 矩阵乘累加
- 微型 edge-ML 推理流程中的卷积与全连接阶段

## 2. 当前仓库结构与软件包组织

当前仓库中与本项目直接相关的目录如下：

```text
RISC_V/
|- hardware/                  # Verilog RTL、Vivado 产物、仿真日志
|- software/                  # 软件包入口、ISA 文档、副本 API、QEMU 集成包
|- docs/                      # 最终报告与主文档
`- test/                      # Verilog 测试平台、QEMU bare-metal 运行验证程序
```

本次软件方向验收以 `software/` 下的文件为准：

- `software/README.md`
- `software/docs/custom_riscv_vector_matrix_isa_spec.md`
- `software/include/custom_riscv_ext.h`
- `software/include/custom_riscv_ext_ref.h`
- `software/src/custom_riscv_ext_ref.c`
- `software/tests/test_custom_ext.c`
- `software/tests/benchmark_custom_ext.c`
- `software/demo/tiny_edge_ml_demo.c`
- `software/qemu/README.md`
- `software/qemu/README_RISCV_CUSTOM.md`
- `software/qemu/insn32.decode.fragment.txt`
- `software/qemu/customext_semantics.c`
- `software/qemu/target/riscv/*`
- `software/qemu-upstream/qemu-6.2.0/*`

## 3. RTL 与硬件实现状态

### 3.1 主 RTL 文件

当前实际 RTL 位于：

- `hardware/RV.v`
- `hardware/RISC_V.srcs/RV.v`

当前 RTL 已实现：

- `CUSTOM-0` / `CUSTOM-1` 指令译码
- 8 个矩阵寄存器 `m0` ~ `m7`
- 每个矩阵寄存器保存 `4x4x32-bit`
- 向量值运算数据通路
- `SystolicArray4x4Int` 脉动阵列模块
- 矩阵 load / store / MAC 控制路径

### 3.2 Packed-vector 指令

当前 RTL 在 `CUSTOM-0`（`opcode = 0x0B`）中实现了 5 条 packed-vector 指令：

- `vadd8` / 兼容别名 `V`
- `vabsdiff8` / 兼容别名 `VR`
- `vcmpgt8` / 兼容别名 `VCOM`
- `vdot3r` / 兼容别名 `CONV3`
- `vdot3f` / 兼容别名 `MUL3`

RTL 中统一使用正式命名：

- `OPCODE_CUSTOM0`
- `VEC_ADD8`
- `VEC_ABSDIFF`
- `VEC_CMPGT`
- `VEC_DOT3R`
- `VEC_DOT3F`

### 3.3 矩阵 / 脉动阵列指令

当前 RTL 在 `CUSTOM-1`（`opcode = 0x2B`）中实现了以下矩阵指令：

- `mzero`
- `mld.w`
- `mst.w`
- `mmasa.w`
- `mmada.h`
- `mmaqa.b`

对应功能如下：

- `mzero`：清零矩阵寄存器
- `mld.w`：从内存装载 `4x4` 矩阵
- `mst.w`：将矩阵寄存器回写内存
- `mmasa.w`：`int32 x int32 -> int32 accumulate`
- `mmada.h`：2 路 `int16` 打包乘加
- `mmaqa.b`：4 路 `int8` 打包乘加

这与 quadrilatero 的关系是“核心思想复现”：

- 已复现矩阵寄存器驱动的矩阵 MAC 加速思路
- 已实现 `4x4` 脉动阵列风格计算结构
- 未实现 `CORE-V-X-IF`、`OBI`、128-bit LSU 和完整编译器后端自动化

## 4. ISA 规范与编码实现

### 4.1 指令编码规则

当前正式 ISA 文档位于：

- `docs/custom_riscv_vector_matrix_isa_spec.md`
- `software/docs/custom_riscv_vector_matrix_isa_spec.md`
- `docs/custom_ext_isa.md`

编码规则如下：

- `CUSTOM-0 = 0x0B`
- `CUSTOM-1 = 0x2B`
- `funct3 = 000`

向量指令采用标准 R-type 格式，通过 `funct7` 区分：

- `vadd8`
- `vabsdiff8`
- `vcmpgt8`
- `vdot3r`
- `vdot3f`

矩阵指令采用当前 RTL 对应的专用字段编码，文档中已给出：

- `mzero`
- `mld.w`
- `mst.w`
- `mmasa.w`
- `mmada.h`
- `mmaqa.b`

### 4.2 文档完成度

ISA 规范中已经明确给出：

- 每条向量指令的 32 位编码含义
- 每条矩阵指令的编码字段说明
- 向量指令 `.insn r` 调用方式
- 矩阵指令 `.word` 封装方式
- 正式命名与旧别名的映射关系

因此，软件方向要求的“自定义 RISC-V 向量 / 矩阵指令集规范（ISA）”已经完成。

## 5. C 语言 API 与软件封装

### 5.1 软件封装位置

当前软件封装主入口位于：

- `software/include/custom_riscv_ext.h`

该文件已经提供以下向量 API：

- `customext_vadd8`
- `customext_vabsdiff8`
- `customext_vcmpgt8`
- `customext_vdot3r`
- `customext_vdot3f`

同时保留兼容别名：

- `customext_v`
- `customext_vr`
- `customext_vcom`
- `customext_conv3`
- `customext_mul3`

### 5.2 固定矩阵寄存器封装

当前矩阵封装采用固定矩阵寄存器路径，已经提供：

- `customext_mzero_m0`
- `customext_mzero_m1`
- `customext_mzero_m2`
- `customext_matrix_load_m1`
- `customext_matrix_load_m2`
- `customext_matrix_store_m0`
- `customext_matrix_mac_w_m0_m1_m2`
- `customext_matrix_mac_h_m0_m1_m2`
- `customext_matrix_mac_b_m0_m1_m2`

因此，软件方向要求的“指令封装库（C 语言 API）”已经完成。

## 6. 纯软件参考模型

当前纯软件参考模型位于：

- `software/include/custom_riscv_ext_ref.h`
- `software/src/custom_riscv_ext_ref.c`

已经实现的纯软件参考算法包括：

- `customext_ref_vadd8`
- `customext_ref_vabsdiff8`
- `customext_ref_vcmpgt8`
- `customext_ref_vdot3r`
- `customext_ref_vdot3f`
- `customext_ref_matrix_zero_i32`
- `customext_ref_matrix_mac_w_t`
- `customext_ref_matrix_mac_w_std`
- `customext_ref_conv1d3_valid_i8`

该参考模型用于：

- 硬件语义对照
- 软件测试对照
- QEMU helper 语义对照
- 性能对比中的纯软件基线

因此，“纯软件参考实现（用于对比加速比）”已经完成。

## 7. 功能测试、性能对比与 Edge-ML Demo

### 7.1 功能测试程序

当前功能测试程序位于：

- `software/tests/test_custom_ext.c`

测试覆盖内容包括：

- packed-vector 结果检查
- `4x4 int32` 矩阵 MAC 参考结果检查
- 小型 conv 示例结果检查

本次已经在 WSL 主机上完成参考模型运行验证，输出为：

```text
[vector] vadd8     = 0x12233445
[vector] vabsdiff8 = 0x10213243
[vector] vcmpgt8   = 0xffffffff
[vector] vdot3r    = 153
[vector] vdot3f    = 153
[matrix] 4x4 int32 MAC reference passed
[demo] conv outputs = {2, 2, 2, 2}
PASS: software-side custom extension tests completed
```

因此，“功能测试程序”已经完成并验证通过。

### 7.2 性能对比基准

当前性能对比基准程序位于：

- `software/tests/benchmark_custom_ext.c`

已实现以下对比框架：

- `vadd8` 纯软件 vs 指令接口版本
- `vdot3r` 纯软件 vs 指令接口版本
- `matmul` 纯软件 vs 矩阵接口版本

当前 benchmark 框架是完整的，但在 x86 主机上运行时，`customext_rdcycle()` 会回退为 0，因此主机侧输出的周期值全部为 0。也就是说：

- “性能对比基准程序”已经完成
- “软件基线与硬件接口对照框架”已经完成
- “有意义的周期 / 加速比数据”仍需在合适的 RISC-V 运行环境中进一步采集

### 7.3 边缘机器学习微型 Demo

当前微型 demo 位于：

- `software/demo/tiny_edge_ml_demo.c`

该程序实现了：

- 基于 `vdot3r` 的 conv3 滑窗阶段
- 一个小型全连接打分阶段
- 二分类输出

本次在参考模型下运行结果为：

```text
Tiny edge-ML demo
conv = {-5, 3, 4, -5}
score = -8
class = 0
```

因此，“边缘机器学习微型 demo（卷积 / 矩阵推理）”已经完成并验证通过。

## 8. RTL 仿真验证

Verilog 行为级测试平台位于：

- `hardware/RISC_V.runs/test_RV_custom.v`

仿真日志位于：

- `hardware/RISC_V.runs/xsim.log`

当前日志中已确认存在：

```text
PASS: custom vector instructions and systolic matrix path verified.
```

说明当前 RTL 已经完成：

- 向量指令通路验证
- 矩阵寄存器路径验证
- 脉动阵列矩阵 MAC 路径验证

## 9. QEMU 6.2.0 补丁、编译与最终运行验证

### 9.1 软件包内 QEMU 集成资源

当前软件包内的 QEMU 集成文件包括两层：

第一层是通用准备资产：

- `software/qemu/README.md`
- `software/qemu/insn32.decode.fragment.txt`
- `software/qemu/customext_semantics.c`

第二层是 QEMU 6.2.0 版本化补丁资产：

- `software/qemu/README_RISCV_CUSTOM.md`
- `software/qemu/target/riscv/cpu.h`
- `software/qemu/target/riscv/helper.h`
- `software/qemu/target/riscv/meson.build`
- `software/qemu/target/riscv/translate.c`
- `software/qemu/target/riscv/op_helper.c`
- `software/qemu/target/riscv/customext.decode`
- `software/qemu/target/riscv/insn_trans/trans_custom.c.inc`

### 9.2 实际上游树补丁

真实 QEMU 上游树位于：

- `software/qemu-upstream/qemu-6.2.0`

已经实际修改并成功编译的关键文件包括：

- `target/riscv/cpu.h`
- `target/riscv/helper.h`
- `target/riscv/meson.build`
- `target/riscv/translate.c`
- `target/riscv/op_helper.c`
- `target/riscv/customext.decode`
- `target/riscv/insn_trans/trans_custom.c.inc`

补丁内容覆盖：

- QEMU CPU 状态中的矩阵寄存器
- 自定义 decodetree 文件
- packed-vector helper
- matrix helper
- 自定义翻译钩子
- `decode_customext()` 调用路径

### 9.3 编译结果

本次已经在 WSL 中完成：

- `riscv64-linux-gnu-gcc` 工具链可用性确认
- patched `QEMU 6.2.0` 上游树成功编译
- `qemu-system-riscv64 --version` 验证通过

因此，QEMU 补丁不再是模板，而是已经进入“真实可编译”状态。

### 9.4 最终运行验证

为了完成最终系统级运行验证，本次新增了 bare-metal 运行验证程序：

- `test/qemu_runtime_start.S`
- `test/qemu_runtime.ld`
- `test/qemu_runtime_custom_ext.c`
- `test/qemu_runtime_custom_ext.elf`

该程序在 patched `qemu-system-riscv64` 上直接执行自定义指令，并通过 UART 输出结果。最终运行结果为：

```text
QEMU custom extension runtime validation
[PASS] vadd8 = 0x12233445
[PASS] vabsdiff8 = 0x10213243
[PASS] vcmpgt8 = 0xFFFFFFFF
[PASS] vdot3r = 0x0000000E
[PASS] vdot3f = 0x0000000A
[PASS] mmasa.w identity matmul
PASS: patched QEMU executed custom vector and matrix instructions.
```

这说明以下路径已经完成最终验证：

- `CUSTOM-0`：`vadd8`、`vabsdiff8`、`vcmpgt8`、`vdot3r`、`vdot3f`
- `CUSTOM-1`：`mzero`、`mld.w`、`mmasa.w`、`mst.w`
- patched QEMU 6.2.0 可正确解释并执行当前自定义向量 / 矩阵指令

因此，“QEMU 指令仿真补丁”不仅已经完成，而且已经完成了实际运行验证。

## 10. 软件方向最终产出物完成情况

按照软件方向的 6 项最终产出物逐项核对，当前状态如下：

1. 自定义 RISC-V 向量 / 矩阵指令集规范（ISA）
   - 已完成
2. 指令封装库（C 语言 API）
   - 已完成
3. 功能测试程序
   - 已完成
4. 纯软件参考实现（用于对比加速比）
   - 已完成
5. 边缘机器学习微型 demo（卷积 / 矩阵推理）
   - 已完成
6. QEMU 指令仿真补丁
   - 已完成，且已补齐最终运行验证

因此，**软件方向最终产出物已经全部完成**。

## 11. 当前仍需如实说明的边界

虽然软件方向产出物已全部具备，但仍有两个边界需要在报告中保留：

1. 当前 benchmark 程序已经完成，但主机侧并没有得到有效周期数；后续若需要正式论文级加速比图表，应在真实 RISC-V 环境或定制 guest benchmark 环境中重新测量。
2. 当前矩阵扩展是基于本地教学核的简化实现，体现了 quadrilatero / TPU 风格矩阵加速思想，但不是完整的工业级矩阵协处理器 SoC 集成。

## 12. 最终结论

截至 2026/04/07，当前项目已经形成一套与仓库文件完全一致的最终实现：

- RTL 已实现 5 条 packed-vector 指令与 6 条矩阵指令
- `4x4` 脉动阵列矩阵 MAC 路径已接入处理器
- ISA 文档、汇编封装、C API、纯软件参考模型均已完成
- 功能测试、性能对比框架和 edge-ML demo 均已完成
- XSIM RTL 验证已通过
- QEMU 6.2.0 自定义指令补丁已完成并成功编译
- patched QEMU 已实际运行 bare-metal 测试程序并成功执行自定义向量 / 矩阵指令

因此，本项目当前最准确的最终定位是：

> 一个已经完成 RTL、软件封装、功能测试、QEMU 6.2.0 补丁和系统级运行验证的自定义 RISC-V 向量 / 矩阵加速原型系统。
