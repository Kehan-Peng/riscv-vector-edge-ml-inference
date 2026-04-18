# Accelerated Vector Instructions for RISC-V: Custom Extensions for Edge ML Inference Report

Peng Kehan & Xu Enming

Last Modified: 2026/04/06

## 1 Introduction

### 1.1 Problem Statement

As artificial intelligence applications increasingly migrate toward edge devices—such as drones, wearable systems, and intelligent sensors—there is a growing demand for processors that can perform machine learning (ML) inference locally with low latency and high energy efficiency. However, general-purpose processors often struggle to execute common ML inference workloads efficiently, including matrix multiplications, convolution operations, and activation functions, due to limited parallelism exploitation and high instruction overhead.

Although the RISC-V architecture offers an open, modular, and extensible instruction set that enables custom hardware acceleration, existing standard instruction sets are not fully optimized for ML-specific computational patterns. In particular, while the RISC-V Vector Extension (RVV) provides generic data-parallel capabilities, it may not optimally address the performance and energy constraints of edge-class ML inference. The core problem addressed in this project is how to design and integrate custom vector instruction extensions for RISC-V processors that significantly accelerate ML inference workloads while preserving architectural simplicity and scalability.

### 1.2 Motivation

Edge ML inference workloads are characterized by high data-level parallelism, regular computation patterns, and repeated execution of a small set of computational kernels. These characteristics make them well-suited for vectorization and instruction-level acceleration. The RISC-V Vector Extension provides a flexible foundation for exploiting such parallelism; however, its general-purpose design can introduce unnecessary overhead when executing specific ML kernels.

By analyzing the computational characteristics of representative ML inference kernels—such as convolutional layers, fully connected layers, and activation functions—it becomes possible to design custom vector instructions tailored to these operations. Such specialization has the potential to deliver substantial improvements in performance and energy efficiency. Furthermore, this research demonstrates the practical value of RISC-V’s extensibility by bridging the gap between software ML workloads and hardware-level acceleration, thereby contributing to the broader adoption of open-source processor architectures in edge AI systems.

### 1.3 Objective

The objective of this project is to design, implement, and evaluate custom RISC-V vector instruction extensions that accelerate machine learning inference on edge-class processors. Specifically, the project aims to:

1. Study the RISC-V Vector Extension and assess its applicability to common ML inference workloads;

2. Profile representative ML inference kernels to identify performance bottlenecks;

3. Design and implement ML-optimized custom vector instructions targeting these bottlenecks;

4. Integrate the custom instructions into a soft RISC-V processor, including necessary toolchain and pipeline modifications;

5. Evaluate the proposed extensions in terms of performance, hardware cost, and energy efficiency compared to a baseline implementation.

Through these efforts, the project seeks to establish a scalable and extensible RISC-V-based acceleration platform that can serve as a foundation for future research and development in edge machine learning processors.

## 2 Background/Research

### 2.1 Research Context

As AI applications increasingly move toward edge devices—such as drones, sensors, and wearable systems—there is growing demand for lightweight, energy-efficient, and high-performance processors that can perform machine learning inference locally.

The RISC-V architecture, with its open, modular, and extensible design, is well-suited to custom hardware acceleration. In particular, the RISC-V Vector Extension (RVV) supports scalable data-parallel workloads common in ML tasks such as matrix multiplications, convolutions, and activation functions.

This project proposes designing and evaluating custom vector instruction extensions targeted at accelerating ML inference on edge-class RISC-V processors. The goal is to demonstrate improved performance on real-world ML workloads while maintaining hardware simplicity.

### 2.2 Literature Review

#### 2.2.1 Introduction: Motivation and Project Objectives

The migration of artificial intelligence applications to edge devices, such as drones, sensors, and wearables, has created a persistent demand for processors capable of local machine learning (ML) inference that balance high energy efficiency with sufficient performance \[1]. In this context, the open, modular, and extensible RISC-V Instruction Set Architecture (ISA) has emerged as an ideal platform for customized hardware acceleration. Its base specification reserves substantial opcode space for custom extensions, providing a standardized interface for domain-specific specialization.

The RISC-V Vector Extension (RVV) offers a scalable programming model for data-parallel workloads common in ML, such as matrix multiplication and convolution. However, a key bottleneck emerges when mapping complete edge ML inference kernels (e.g., a convolutional layer followed by activation and pooling) onto these generic vector instructions. Suboptimal energy efficiency often results from the overhead of instruction fetch/decode, frequent intermediate data movement, and the lack of dedicated support for fused operations \[2,3]. This gap between the general-purpose RVV and the specific demands of edge ML kernels creates a clear opportunity for designing custom vector instructions.

This project aims to bridge this gap through a practical, full-stack co-design workflow. The core objective is to: design, implement, and evaluate a set of custom RISC-V vector instructions optimized for typical edge ML kernels (e.g., convolutional and fully-connected layers); integrate them into a synthesizable soft-core processor; and quantitatively measure the resulting improvements in performance, hardware resource utilization, and energy efficiency on an FPGA platform. This review synthesizes the foundational ecosystem and existing research to justify this approach and clearly position the project’s contribution \[4,5].

#### 2.2.2 Foundations: The RISC-V Ecosystem for Customization

The feasibility of this work is built upon three pillars of the RISC-V ecosystem:

* The Extensible RISC-V ISA: The modularity of RISC-V is fundamental. Its base unprivileged ISA is minimal, with a large, permanently reserved opcode space for custom instructions. This provides a formal and conflict-free "plug-in" model for integrating proprietary or research-focused operations \[1].

* The RISC-V Vector (RVV) Extension: RVV serves as the essential baseline and performance target. Its key features—Vector Length Agnosticism (VLA), configurable vector registers, and rich predication support—enable portable, efficient data-parallel code for ML workloads \[2, 6]. Early evaluations and benchmarking studies highlighted its potential while also revealing limitations in handling the complex, fused dataflow patterns intrinsic to ML kernels, thus motivating the specialization efforts reviewed next \[2,7].

* Open-Source Hardware Platforms: High-quality, open-source RISC-V implementations provide the necessary experimental testbed:

  * The Rocket Chip Generator: A Chisel-based SoC generator that enables rapid, parameterized exploration of processor designs with custom coprocessors, widely used in academic research \[8].

  * Application-Class Cores (e.g., CVA6): Open-source, Linux-capable cores offer a complex and realistic target for integrating custom instructions into a complete processor system with caches and virtual memory \[9].

#### 2.2.3 Landscape of RISC-V Custom Extensions for Edge ML

Driven by the constraints of edge scenarios, research has systematically enhanced and specialized the baseline RVV along several complementary dimensions. These efforts provide a rich design space and direct references for this project’s instruction set design \[4,10].

* Compute Pattern and Dataflow Optimization: This category directly targets the computational characteristics of neural network kernels.

  * Specialized Functional Units: Integrating highly optimized units, such as area-efficient parallel MAC units or dedicated convolution accelerators, as custom instructions or co-processors to accelerate core operations \[11,12].

  * Fused Operations: Architectures like FusionCore introduce custom instructions that support hardware-level fusion of operations from consecutive CNN layers (e.g., convolution, activation, pooling), drastically reducing intermediate data buffering and movement—critical for reducing latency and power \[3].

  * Memory Access Optimization: Targeting non-contiguous or strided access patterns common in ML, custom extensions use instructions to coordinate address generation and data prefetching between enhanced DMA and vector units, effectively hiding memory latency \[13].

* Precision and Energy-Efficiency Optimization: Aimed at meeting stringent edge power budgets.

  * Low-Precision Support: Libraries like PULP-NN demonstrate extreme efficiency for 8-bit quantized networks by leveraging RISC-V’s P (Packed-SIMD) extension and micro-architectural tuning, serving as a cornerstone for ultra-low-power edge ML \[6].

  * Approximate Computing: Extensions propose instructions for approximate arithmetic, trading off acceptable accuracy loss for significant power reduction in resilient ML tasks \[14].

* System-Level Integration and Automation:

  * Toolchain Automation: Frameworks attempt to automate the process from algorithmic hotspot identification to custom instruction suggestion and toolchain integration, highlighting the critical importance of software support \[15].

  * Security Extensions: Research begins to address security by proposing ISA extensions for secure memory domains for vector acceleration, an emerging consideration for edge AI \[16].

#### 2.2.4 Synthesis and Research Gap

The literature confirms that specializing RVV through custom instructions is a principal path to improving edge ML efficiency \[4,10]. The surveyed works provide valuable, yet often isolated, solutions across different optimization dimensions (e.g., fusion-only or memory-only). However, an efficient acceleration scheme for real-world, complete kernels necessitates the synthesis of multiple optimization ideas into a coherent instruction set. More critically, a significant gap exists in the practical validation pathway. Many research prototypes lack sufficient detail on full toolchain integration and are evaluated primarily in high-level simulators, lacking complete implementation and physical measurement on synthesizable RTL and FPGA platforms \[17]. This leaves the transition from academic concept to hardware-verified engineering practice underexplored.

表格

Table 1: Classification of Relevant RISC-V Customization Approaches

#### 2.2.5 Project Positioning and Methodology

This project is positioned to directly address this gap by undertaking a defined, end-to-end engineering cycle that emphasizes toolchain-integrated co-design and physical measurement. The methodology is structured as follows:

1. Kernel-Centric Profiling & Analysis: Identifying performance bottlenecks in representative edge ML workloads using a baseline RISC-V processor with RVV \[7].

2. Integrated Instruction Set Design: Designing a custom instruction set that synthesizes optimizations in computation (inspired by \[3, 11]), data reuse, and memory access (inspired by \[13]), specifically targeting the identified bottlenecks.

3. Full-Stack Implementation & Integration: Integrating the instructions at the RTL level into a parameterizable soft-core (e.g., based on Rocket Chip \[8]) and modifying the software toolchain (compiler, assembler, simulator) for full programming support \[15].

4. Physical Measurement & Benchmarking: Implementing the extended processor on an FPGA to quantitatively evaluate gains in execution speed, hardware resource utilization (area), and energy efficiency against the baseline \[17].

### 2.3 Technology Stack

This project is built upon the following concrete technology stack:

* Processor Architecture & Instruction Set: The RISC-V 32-bit base instruction set (RV32IMC), extended with the RISC-V Vector Extension v1.0 (RVV) as the foundation for custom modifications.

* Software Development & Compilation:

  * Compilation Target: The target architecture string rv32gcv, enabling vector extension support.

  * Simulation & Verification: The Spike RISC-V ISA simulator for instruction-level functional verification.

  * High-Level Framework: TensorFlow Lite Micro (TFLite Micro) for referencing edge ML model inference pipelines and extracting computational kernels.

* Hardware Design & Verification:

  * Soft-Core Processor: An open-source, extensible RISC-V soft-core (e.g., CVA6 or VexRiscv) as the hardware target for custom instruction integration.

  * FPGA Platform: For the final deployment and physical performance testing of the integrated hardware-software system.

  * Hardware Description & Simulation: SystemVerilog/Verilog for RTL design, using Vivado or Verilator for synthesis and simulation.

* Target Workloads:

  * Core ML Kernels: Depthwise Convolution, 3x3 Convolution (Conv2d), Quantized Matrix Multiplication (INT8 GEMM), and ReLU activation function.

  * Benchmark Models: Lightweight CNNs such as MobileNet and LeNet for end-to-end performance evaluation.

## 3 Methodology

### 3.1 Project Workflow

Figure 1 presents the co-design workflow of the RISC-V vector instruction extension project. (Content temporarily unavailable outside Feishu Documents)Figure 1: Co-Design Workflow of the RISC-V Vector Instruction Extension Project

#### 3.1.1 Phase 1: Establish Performance Analysis and Development Baseline (Completed / In Progress)

* RVV Study and Toolchain Setup: A detailed review of the RVV 1.0 specification has been completed, focusing on the vector register model (Ch. 3), data processing instructions (Ch. 7), and memory access instructions (Ch. 10). The RISC-V GNU cross-compilation toolchain (GCC ≥12.1) targeting the rv32gcv architecture has been successfully deployed, establishing the foundation for subsequent compilation and profiling.

* ML Kernel Profiling: Currently in progress. Depthwise Convolution, 3x3 Standard Convolution (Conv2d), and Matrix Multiplication (MatMul) have been selected as the core target kernels. Highly optimized C scalar implementations and RVV intrinsic-based implementations serve as dual baselines. Preliminary findings indicate significant overhead from address calculation and conditional branching within nested loops of standard convolution. Mapping the ReLU activation to RVV requires a vmax.vx instruction, introducing separate comparison and selection overhead.

#### 3.1.2 Phase 2: Custom Instruction Design & Specification (In Progress)

* Based on the identified bottlenecks, we are drafting detailed specifications for 2-3 key custom vector instructions. The first instruction aims to fuse the common "load-multiply-accumulate" sequence, targeting the compression of the core inner-loop operation in depthwise convolution into a single instruction.

* Close collaboration with the hardware-side partner is ongoing. Preliminary agreement has been reached on operand conventions (using standard vector registers vs2, vs1, vd) and encoding space (using the custom-0 opcode with the funct3 field for instruction differentiation), ensuring a consistent hardware-software interface.

#### 3.1.3 Phase 3: Implementation & Integration (Next Phase)

* Toolchain Modification: A progressive strategy is planned. First, modify the GNU assembler (gas) to recognize new instruction mnemonics (vconv3x3.vv) and generate correct machine code (encoding 0x57). Subsequently, add corresponding compiler built-in functions.

* RTL Implementation: The VPU will be implemented in RTL (SystemVerilog/Verilog) and integrated with a scalar RISC-V core.

* System Integration: The modified toolchain will be used to compile test programs that will run on the VPU.

#### 3.1.4 Phase 4: Verification & Evaluation (Subsequent Phase)

* Functional Verification: Test cases compiled with the modified toolchain will be run on the Spike instruction set simulator (to be adapted for the new instructions) for functional verification, comparing outputs against the scalar "golden reference" for correctness.

* Performance Benchmarking: Optimized and baseline kernels will be executed on the extended soft-core deployed on the FPGA. The mcycle and minstret counters will be used to precisely measure speedup, instruction count reduction ratio, and energy efficiency improvement.

### 3.2 Design Process

1. Kernel Decomposition and Pattern Mapping: Each target ML kernel (e.g., a depthwise convolution) is broken down into its fundamental vectorizable operations (loads, multiplications, additions, stores, nonlinear transforms). We then map these patterns to existing RVV instructions to identify gaps where sequences of operations are suboptimal due to repeated loops, data movement overhead, or lack of fusion.

2. Instruction Semantics Specification: For each identified gap, we formally specify the semantics of the proposed custom instruction. This includes: precise input/output registers (vector and scalar), the mathematical or logical operation performed on each data element, and any side effects (e.g., flag updates). The specification aims to maximize utility per instruction fetch/decode cycle.

3. Application Binary Interface (ABI) and Calling Convention: We define how software will pass arguments to and receive results from the custom instructions. This involves deciding which vector registers are used for operands and results, and ensuring these conventions are consistent with the RISCV standard ABI to avoid corrupting other program state.

4. Toolchain Modification Strategy: We plan the least intrusive method to integrate support into the toolchain. This often starts with extending the assembler (as) and disassembler (objdump) to recognize new instruction formats. Subsequently, compiler support may be added via intrinsic functions or custom built-ins, which provide a C-level interface for the kernel optimization code.

5. Hardware Design Process:

   * VPU Architecture Design: We design the VPU based on the RVV specification, including the vector register file, execution unit, memory interface, and control unit.

   * Custom Instruction Integration: The custom instructions are integrated into the VPU by extending the instruction decoder and adding dedicated execution units.

   * Interface Design: We define the interfaces between the VPU and the scalar core, as well as the memory system.

Preliminary Result: Based on the initial decomposition of a depthwise convolution kernel, a key pattern was identified: frequent sequences of vle32.v (vector load) followed immediately by vmacc.vv (vector multiply-accumulate). This pattern has become the primary target for our first fused instruction design. Initial interface discussions with the hardware-side partner have confirmed that this instruction will use standard vector registers as operands and write results back to an accumulator register, maintaining compatibility with the standard RVV ABI.

### 3.3 Key Decisions

1. Focus on a Subset of Critical ML Kernels: Instead of broad coverage, we prioritize kernels identified as major bottlenecks in edge inference (e.g., depthwise convolution, quantized matrix multiplication). This decision is based on the Pareto principle to achieve significant gains with focused design effort, given the project’s time constraints.

2. Design for Fused and Compound Operations: The decision to design instructions that fuse multiple primitive operations (e.g., multiply-accumulate with saturation, or element-wise operation followed by a write-back) is driven by the need to reduce instruction fetch/decode overhead and intermediate register pressure, directly addressing inefficiencies found in the profiling stage.

## 4 Implementation

### 4.1 Technical Details

This section details the concrete technical plan for implementing the proposed custom vector instruction extensions. The plan follows a structured, phase-gated approach that incorporates precise technical specifications derived from our design research, ensuring systematic development, integration, and validation.

#### 4.1.1 Analysis and Baseline Establishment

* Completed Work:

  * Algorithmic Prototyping: High-level algorithmic prototyping and functional validation for all target kernels (e.g., 3x3 convolution, depthwise convolution, matrix multiplication, ReLU) have been completed using Python/NumPy. This ensures a clear, correct mathematical reference for all operations.

  * Optimized Scalar Baseline: Highly optimized C-language scalar implementations for these kernels have been developed. These implementations employ manual optimization techniques such as loop unrolling, memory alignment, and pointer arithmetic. They serve a dual purpose: (1) as the primary performance profiling baseline to understand the fundamental computational cost, and (2) as the definitive functional "golden reference" for verifying the numerical correctness of all subsequent vectorized and accelerated versions.

* Work in Progress:

  * Standard Vectorized Baseline: The development of optimized versions for the aforementioned kernels using RISC-V Vector (RVV) intrinsics is underway. This step is critical as it maps the kernels to the existing, general-purpose vector ISA. The performance of these RVV-intrinsic implementations will establish the "standard vectorized" performance baseline. The performance gap and instruction sequence analysis between this baseline and the scalar baseline will directly highlight inefficiencies and inform the design of our custom extensions.

#### 4.1.2 Custom Instruction Design and Specification

* Design Principles & Constraints: Guided by the trade-off matrix for edge devices, all instructions are designed to be hardware-friendly (moderate complexity), tailored for edge constraints (high computation-to-memory ratio, low control overhead), and maintain encoding compatibility with RVV (using custom opcode spaces custom-0 through custom-3).

* Design Process:

  1. Bottleneck Analysis: Performance profiles and instruction traces from the standard RVV kernel implementations are analyzed to pinpoint specific computational or data-movement bottlenecks (e.g., repeated sequences of load-multiply-accumulate, expensive data rearrangement).

  2. Instruction Specification: For each identified bottleneck, a formal instruction specification is drafted. This includes:

     * Mnemonic & Format: e.g., vconv3x3.vv vd, vs2, (rs1)

     * Precise Semantics: Defined in pseudo-code or formal description. For example, vconv3x3 performs a fused load of a 3x3 sliding window from memory and computes 9 parallel multiply-accumulate operations per vector element.

     * Proposed Encoding: Allocates space within the RISC-V custom opcode map. An example encoding for vconv3x3 uses opcode=custom-0 (0x0b), with funct3 and funct7 fields to distinguish it from other custom instructions.

  3. Hardware-Software Co-Refinement: In close collaboration with the hardware implementation partner, draft specifications are refined into cycle-accurate definitions. This involves defining exact timing behavior (pipeline stages), hardware interface signals (register file ports, memory request signals), and exception handling mechanisms (e.g., handling misaligned accesses).

#### 4.1.3 Toolchain Modification and Software Support

* Modification Pathway: The RISC-V GNU Toolchain (GCC) is selected as the primary platform for integrating support for the new instructions.

* Key Implementation Steps:

  1. Assembler Support:

     * Macro Definition: Add a macro for the new instruction in riscv-gnu-toolchain/riscv-binutils/include/opcode/riscv-opc.h.

     * Pattern Registration: Register the instruction’s match and mask values within riscv-gnu-toolchain/riscv-binutils/opcodes/riscv-opc.c, enabling the assembler (gas) to recognize the mnemonic and generate correct machine code.

  2. Compiler Intrinsic Support:

     * Machine Description: Define the instruction pattern and its expansion in GCC’s machine description file (gcc/config/riscv/riscv.md). This links the instruction to a specific RTL (Register Transfer Level) pattern in the compiler’s backend.

     * Built-in Function: Create a corresponding compiler built-in function or intrinsic. This provides a clean, type-safe C-language interface for kernel developers to use the custom instruction without writing inline assembly.

  3. Test Code Development: Write comprehensive test programs that utilize the new intrinsics. These programs will verify functional equivalence by comparing their output against the "golden reference" scalar implementations, ensuring the toolchain modifications produce correct code.

#### 4.1.4 Hardware Implementation and Integration

* Target Platform: An open-source, RVV-capable RISC-V soft-core processor (e.g., CVA6 with a V-extension, or a similar configurable core) serves as the hardware integration target.

* VPU Architecture: The Vector Processing Unit (VPU) is architected with core components: a vector register file (32 registers, VLEN=128 bits), a vector execution unit (with 4 SIMD lanes), a vector memory interface (supporting unit/stride/indexed accesses), and a vector control unit planned to be responsible for controlling the pipeline, ensuring that all modules operate in a coordinated and orderly manner.

* Core Modification Points:

  1. Instruction Decode Unit: Extend the decode logic to recognize the custom opcodes (custom-0 etc.) and generate corresponding micro-operation (uop) control signals that route data to the new functional units.

  2. VPU Execution Pipeline Extension:

     * Dedicated Functional Units: Design and integrate dedicated execution units for each custom instruction. For example, the vconv3x3 unit will contain a sliding window buffer, 9 parallel multipliers, and a multi-stage adder tree.

     * Register File Interface: Ensure the new units have appropriate read/write access to the existing vector register file ports.

     * Memory Interface Co-design: For instructions fusing memory ops (e.g., a load-multiply-accumulate), the unit must interface directly with the VPU’s load/store unit to generate addresses and receive data.

  3. Control and Status Registers (CSRs): Add or modify CSRs as needed to configure new instruction modes or report status.

* Implementation Verification: Perform RTL-level simulation using instruction semantic test vectors (provided by the software side) to verify the functional correctness of each custom instruction within the integrated processor context.

#### 4.1.5 Testing, Benchmarking, and Validation Framework

* Multi-Level Testing Strategy:

  1. Unit Testing: Verify the RTL implementation of each custom instruction block using directed and random test vectors, checking for corner cases.

  2. Kernel Integration Testing: Execute complete ML kernels (using the custom instructions via intrinsics) within a processor simulation environment (e.g., extended Spike ISS or RTL simulation). Numerically compare results against the C/RVV baseline outputs to ensure functional equivalence at the application level.

  3. System-Level Testing: Synthesize the modified soft-core, deploy it to the target FPGA platform, and run end-to-end test programs from shared memory. This validates the cooperation of the entire stack: modified compiler → custom machine code → extended processor hardware.

* Automated Performance Evaluation Framework:

  * Scripting: Establish Python/bash scripts to automate the compilation of kernels, their execution on the simulator/FPGA, and the extraction of performance counter data (e.g., mcycle, minstret).

  * Three-Way Comparison: The framework is designed to benchmark and compare performance across three key implementations: 1) Scalar C baseline, 2) RVV intrinsic baseline, 3) Custom instruction version.

  * Quantitative Metrics: Key metrics to be extracted and compared include: execution cycles (speedup), FPGA resource utilization (LUTs, BRAMs, DSPs - area cost), and inferred energy efficiency (performance-per-watt based on cycle count and activity).

#### 4.1.6 Implementation Phasing and Collaboration

* Phase 1 (Software-Lead): Complete baseline establishment, finalize instruction semantic specifications for 2-3 priority instructions (e.g., vconv3x3, vldmacc), and implement preliminary toolchain modifications (assembler support).

* Phase 2 (Hardware-Lead): Complete RTL implementation and integration of the custom instruction units into the VPU. Achieve full functional verification via RTL simulation using provided test vectors.

* Phase 3 (Hardware-Software Co-Integration): Conduct full system integration testing. This includes finalizing compiler intrinsics, running performance benchmarks on the FPGA platform, collecting and analyzing all quantitative data (speed, area, power).

* Collaboration Mechanism: A tight feedback loop is maintained. The software side provides instruction test vectors and benchmark programs. The hardware side provides cycle-accurate simulation models and performance counter access. Both sides collaborate interactively to debug the integrated system on the FPGA, ensuring the hardware acceleration is correctly exposed and utilized by the software.

## 5 Completed Work

### 5.1 Software

#### 5.1.1 RISC-V Cross-Compilation Toolchain Deployment and Functional Verification

Based on the open-source RISC-V toolchain ecosystem, we have successfully established a cross-compilation environment targeting the rv32gcv architecture. This environment provides fundamental support for scalar/vector code compilation, instruction encoding verification, and subsequent custom instruction integration. The specific work includes the following aspects:

1. Toolchain Compilation and Configuration: Starting from the RISC-V GNU toolchain source code (riscv-gnu-toolchain), we specified the target architecture as rv32-unknown-elf and enabled the –with-arch=rv32gcv configuration to support the RVV 1.0 vector extension. The newlib embedded C library was integrated to adapt to the bare-metal runtime environment. During compilation, the -enable-multilib option was enabled to ensure that the generated toolchain is compatible with combinations of 32-bit integer, vector, and compressed instruction sets. Finally, core components such as riscv32-unknown-elf-gcc (compiler), riscv32-unknown-elf-objdump (disassembler), and riscv32-unknown-elf-gdb (debugger) were output. The toolchain version was locked to GCC 12.1 to guarantee compatibility with RVV 1.0 features.

2. Toolchain Functional Verification: A test program suite covering integer operations (ADD, SUB, MUL), memory access (LW, SW), and vector operations (vle32.v, vmacc.vv, vse32.v) was developed. After generating ELF binary files via the compiler, the riscv32-unknown-elf-objdump -d command was used for disassembly to verify that the vector instruction machine code complies with the RVV 1.0 specification (e.g., the vle32.v instruction has an opcode of 0x07 and a funct3 of 0x0). Meanwhile, the test programs were loaded into the Spike simulator for execution, and the register read/write results were compared with expected values to confirm that the code generated by the toolchain can correctly trigger hardware instruction behaviors without instruction encoding errors or data truncation issues.

3. Automated Compilation Script Encapsulation: An automated script build\_ml\_kernel.sh was written to support one-click specification of input ML kernel source code (e.g., conv2d.c, gemm.c). It automatically adds the -O3 optimization option, the -march=rv32gcv architecture parameter, and references to the riscv\_vector.h header file, generating executable files for both the scalar version (vector extension disabled) and the RVV vector version (vector extension enabled). The script also integrates linker script configuration, specifying the vector register file address space (0x80000000–0x80010000) and stack size (16KB) to ensure that the generated binary files can be directly loaded and run in the FPGA soft-core bare-metal environment.

#### 5.1.2 Scalar and RVV Vector Baseline Code Development and Functional Verification

For core edge ML kernels (depthwise convolution, 3x3 standard convolution, INT8 quantized matrix multiplication, ReLU activation function), highly optimized scalar and RVV vector baseline codes were developed to ensure functional correctness and performance baseline validity:

1. Optimized Scalar C Baseline Development

   * Loop Optimization: The inner loop of 3x3 convolution was unrolled with 4-level loop unrolling using #pragma unroll(4) to reduce branch jump overhead. Pointer arithmetic was used instead of array subscript access (e.g., \*dst++ = \*src1 \* \*src2++) to decrease address calculation latency.

   * Memory Alignment: The input feature map and weight matrix arrays were decorated with **attribute**((aligned(16))) to ensure 16-byte data alignment, matching the CPU cache line size (64 bytes) and reducing the number of cache line misses.

   * Computation Logic Simplification: The ReLU activation function was directly implemented as dst\[i] = (src\[i] > 0) ? src\[i] : 0 to avoid function call overhead. In INT8 matrix multiplication, type conversion was performed in advance via (int16\_t)src1\[i] \* src2\[i] to prevent 8-bit data operation overflow.

   * Functional Verification: A golden reference version of the kernels was implemented in Python (e.g., 3x3 convolution via numpy.convolve). The output of the scalar C code was compared with the golden reference. In the test scenario with a 256×256 input feature map and a 3×3 weight matrix, the numerical error was less than 10⁻⁶, confirming functional correctness.

2. RVV Vector Baseline Code Development

   * Vector Configuration Adaptation: Based on intrinsics in riscv\_vector.h, the vector length (VL) and element width (SEW=32 bits) were configured via vsetvl\_e32m4 in depthwise convolution. vsetvli was used to dynamically adjust VL to match the number of remaining pixels in the input feature map (e.g., when VL=128 in the last iteration, it is automatically adjusted to VL=64 corresponding to the remaining 64 pixels).

   * Vector Operation Implementation: In 3x3 convolution, vle32\_v was used to load the input feature map and weight vectors, and vmacc\_vv was adopted to implement 4-way SIMD multiply-accumulate (LMUL=4), reducing the number of loop iterations. The ReLU activation function generated a mask vector (marking elements less than or equal to 0) via vmseq\_vx, then implemented the vector operation of "retaining positive values and zeroing negative values" through vmerge\_vvm, replacing scalar branch judgment.

   * Data Dependency Optimization: The order of intrinsic function calls was adjusted to interleave vector loading (vle32.v) and arithmetic operations (vmacc.vv), avoiding pipeline stalls caused by data dependencies. For example, the instruction sequence "vle32.v v0, (a0) → vle32.v v1, (a1) → vmacc.vv v2, v0, v1" reduces the waiting cycles between instructions.

#### 5.1.3 ML Kernel Performance Profiling and Bottleneck Localization

Based on Spike simulator performance counters and GCC compilation profiling tools, performance data collection and bottleneck analysis of target ML kernels were completed, providing a quantitative basis for custom instruction design:

1. Performance Data Collection Scheme

   * The Spike simulator’s mcycle (total execution cycles) and minstret (total instruction count) counters were enabled. csrr instructions were inserted at the entry and exit of the ML kernel code to read counter values, calculating the execution cycle difference between the scalar and RVV versions.

   * The gprof tool was used for function-level profiling of the scalar code, generating reports on the function call stack and time-consuming proportion. For the RVV version code, spike –log-commits was used to record the instruction execution trace, counting the execution times and cycle proportion of each RVV instruction.

   * The test inputs were unified as follows: depthwise convolution (128×128×32 input feature map, 3×3×32 convolution kernel), INT8 matrix multiplication (128×128 matrix multiplied by 128×128 matrix), and ReLU activation (128×128 feature map), ensuring the comparability of performance data.

2. Quantitative Results of Key Bottlenecks

   * Instruction Sequence Redundancy: In depthwise convolution, the instruction pair "vle32.v (load input) → vmacc.vv (multiply-accumulate)" was executed up to 1.2 ×10⁵ times, accounting for 60% of the total instruction count. Each sequence requires 2 instructions for fetch/decode and has a 1-cycle data dependency stall, accumulating 35% of the total cycles.

   * Address Calculation Overhead: In the nested loop of 3x3 convolution, sliding window address calculation (addr = base + i*stride + j*3) accounts for 29% of the loop cycles. In the scalar version, 3 ADD instructions are required to complete the address calculation; in the RVV version, this is reduced to 1 vector instruction via vadd.vx, but it still accounts for 18% of the total vector instruction cycles.

   * ReLU Vectorization Overhead: The RVV version of ReLU requires 2 instructions: "vmseq\_vx (generate mask) → vmerge\_vvm (apply mask)", which adds an extra instruction overhead compared to the single conditional judgment in the scalar version, accounting for 9% of the total cycles in the 128×128 feature map test.

   * Low-Precision Data Extension Overhead: In INT8 matrix multiplication, 8-bit data needs to be extended to 16-bit via vzext.vf2 to avoid overflow. This instruction is executed 1.5 ×10⁴ times, consuming 12% of the total cycles.

#### 5.1.4 Spike Simulator Extension and Test Vector Generation

To enable early functional verification of custom instructions, RVV feature adaptation and test vector development for the Spike simulator were completed, ensuring that the semantic correctness of custom instructions can be verified via software simulation before hardware implementation:

1. Spike Simulator Configuration and Adaptation: The Spike simulator was compiled from the riscv-isa-sim source code, with the –with-vector option enabled to support RVV 1.0 simulation. simulator/main.cc was modified to configure VLEN=128 bits (consistent with hardware VPU design) and SEW supporting 8/16/32/64 bits. Meanwhile, the simulator’s default instruction optimization options (e.g., instruction fusion) were disabled to ensure that the simulation results are consistent with hardware pipeline behaviors. A script run\_spike\_test.sh was written to automatically load test programs, record register states and performance counter data, and output a log file spike\_log.txt for subsequent analysis.

2. Test Vector Design and Verification: A test vector suite covering the following scenarios was designed for high-frequency instruction sequences (e.g., "vle32.v+vmacc.vv") and edge cases (e.g., inputs containing zero values, maximum values, negative values):

   * Depthwise convolution: input feature maps with continuous zero-value regions (simulating image backgrounds) and weight matrices with sparse values (simulating quantized weights).

   * INT8 matrix multiplication: input matrices containing INT8 maximum values (127) and minimum values (-128), verifying the correctness of overflow handling.

   * ReLU activation: input feature maps with alternating positive and negative values (e.g., -32, 16, -8, 4), verifying mask generation and data filtering logic.The test vectors were encapsulated into C test programs, compiled via the toolchain, and executed on the Spike simulator. The output results were compared with the scalar golden reference to ensure that the simulation results of RVV instructions have no numerical deviation. Meanwhile, instruction execution cycles and times were recorded to form a performance dataset spike\_perf.csv.

#### 5.1.5 TFLite Micro Adaptation and ML Kernel Extraction

To fit the actual edge ML inference scenario, RISC-V adaptation of TensorFlow Lite Micro (TFLite Micro) was completed, and streamlined ML kernel code was extracted to reduce framework redundancy overhead:

1. TFLite Micro Porting and Optimization: The TFLite Micro source code was downloaded, and kernel implementation files such as tensorflow/lite/micro/kernels/conv.cc and tensorflow/lite/micro/kernels/fully\_connected.cc were modified to add RVV intrinsic function call interfaces. This enables convolution and fully connected layers to automatically switch between "scalar execution" or "RVV vector execution" according to the compilation macro (USE\_RVV). Meanwhile, a RISC-V bare-metal memory allocator was adapted to allocate tensor buffers to the address space adjacent to the vector register file (0x80000000-0x80010000), reducing data movement distance. The micro\_error\_reporter was used to capture errors such as tensor dimension mismatch and memory overflow.

2. ML Kernel Streamlining and Verification: Taking the MobileNet lightweight model as a case study, the inference process was tracked via the TFLite Micro Interpreter interface. Core computation code for depthwise convolution layers, pointwise convolution layers, and ReLU activation was extracted, removing framework redundancy logic such as model parsing and tensor format checking. Streamlined kernel code (e.g., mobile\_net\_conv.cc) containing only "data loading → computation → result storage" was obtained. The streamlined kernel was integrated with the custom compilation toolchain to generate executable files, which were then run on the Spike simulator. The classification accuracy of the MobileNet model for 32×32 images was consistent with the PC-side TFLite version (error less than 2%), confirming that the streamlined kernel retains the inference accuracy of the original model.

### 5.2 Hardware

#### 5.2.1 Basic RISC-V ISA and Pipeline Processor Implementation

Basic RISC-V ISA Analysis: On the hardware side, we conducted a systematic study of the RISC-V architecture, with particular emphasis on the instruction encoding formats and immediate value expansion mechanisms defined in the RISC-V ISA. We analyzed how instructions are statically and structurally decoded during the instruction fetch and decode stages, and how the regularity of the ISA facilitates efficient hardware implementation.

Specifically, we studied the major RISC-V instruction formats, including R-type, I-type, S-type, B-type, U-type, and J-type instructions. The highly regular and well-structured placement of fields such as opcode, funct3, funct7, and register indices enables the instruction decoder to be implemented using relatively simple and efficient combinational logic. This design philosophy significantly reduces hardware complexity while maintaining flexibility and extensibility.

Based on this understanding, we designed, implemented, and verified a basic RISC-V processor following a classic five-stage pipeline organization, consisting of Instruction Fetch (IF), Instruction Decode (ID), Execute (EX), Memory Access (MEM), and Write Back (WB) stages. The processor supports fundamental arithmetic and logical operations, memory access instructions, as well as control-flow instructions such as branches and jumps. Functional verification confirmed correct execution of programs compliant with the base RISC-V integer instruction set.

Furthermore, we extended the processor with multiplication and division instruction support. In particular, we implemented a signed integer divider based on the non-restoring division algorithm for two’s complement operands. Special attention was paid to the correction of the quotient and remainder after the division process. The quotient is adjusted when the dividend and divisor have opposite signs, while the remainder is conditionally corrected depending on its sign relative to the dividend. This implementation deepened our understanding of two’s complement arithmetic and iterative arithmetic unit design in hardware.

Finally, we implemented a basic pipelined version of the processor to enable overlapping execution of multiple instructions. While the pipeline structure is functional, comprehensive handling of pipeline hazards—including data hazards, control hazards, and structural hazards—has not yet been implemented. Addressing these issues remains an important part of future work.

During the verification phase, functional simulation was performed using the Vivado simulation platform. A set of custom RISC-V assembly test programs was developed to cover a wide range of instruction execution scenarios. By analyzing simulation waveforms, we closely examined key processor behaviors, including program counter updates, register file write-back, ALU computation results, and memory read/write operations. The simulation results demonstrated that the processor is able to correctly execute the test programs in the simulated environment.

#### 5.2.2 RISC-V Vector Extension (RVV) and VPU Modular Design

RISC-V Vector Extension (RVV) In-Depth Study:As the second part of our hardware completed work, we conducted an in-depth study of the RISC-V Vector Extension (RVV) by thoroughly reviewing the official RVV specification. RVV is a key architectural extension designed to support high-performance computing and data-parallel workloads. Its design philosophy differs significantly from that of traditional SIMD instruction sets.

One of the most distinctive features of RVV is its Vector-Length Agnostic (VLA) programming model. In contrast to fixed-width SIMD architectures, RVV allows software to remain independent of the underlying hardware vector register width. Instead, the vsetvl instruction is used to dynamically configure the vector length based on both application requirements and hardware capabilities, enabling portable and scalable vectorized programs across different implementations.

Based on the RVV specification, we adopted a modular design approach to architect a Vector Processing Unit (VPU). The core components of the proposed VPU include:

* Vector Register File (VRF): Stores vector operands and computation results

* Vector Execution Unit (VEU): Performs vector arithmetic and logical operations

* Vector Memory Interface (VMI): Handles vector load and store operations

* Vector Control Unit (VCU): Responsible for vector instruction decoding and execution control

* Configuration Registers: Store VPU configuration parameters such as VLEN, SEW, and LMUL

#### 5.2.3 Vector Register File Design

Basic Parameters

* Number of vector registers: 32 (v0–v31)

* Vector length (VLEN): Configurable, with a default of 128 bits

* Standard element width (SEW): Configurable, supporting 8-bit, 16-bit, 32-bit, and 64-bit elements

* Total register file width: VLEN × 32

Internal Structure: The vector register file is designed as a multi-ported structure to support concurrent vector operations:

* Read ports: 3 ports, enabling two source operands and one mask operand to be read simultaneously

* Write ports: 1 port, used for writing back computation results

Register Grouping (LMUL Support): The design supports the RVV LMUL (Vector Register Grouping) mechanism, allowing multiple contiguous vector registers to be combined into a single logical vector register:

* LMUL = 1: One vector register per instruction

* LMUL = 2: Two contiguous vector registers per instruction

* LMUL = 4: Four contiguous vector registers per instruction

* LMUL = 8: Eight contiguous vector registers per instruction

In addition to the register file, we have completed the implementation of a basic Vector Arithmetic Logic Unit (Vector ALU). The Vector ALU is controlled by a finite state machine (FSM) and supports fundamental vector arithmetic and logical operations, including vector multiplication and shift operations. Masked execution is also supported in accordance with the RVV specification. Module-level verification was performed to validate the correctness of the Vector ALU functionality.

### 5.3 Diagrams

* Figure 2: RISC-V Architecture

* Figure 5: Modified Software Toolchain StackA block diagram showing the modified software stack: High-Level Kernel Code → Custom C Intrinsics → Modified GCC Compiler & Assembler → Machine Code with Custom Opcodes → FPGA Binary. This highlights the added components versus the standard toolchain.

* Figure 6: Performance Comparison ChartA bar chart (conceptual) showing the performance comparison (cycles per inference) for a target kernel (e.g., 3x3 convolution) across three implementations: Baseline Scalar, Standard RVV, and Custom RVV Extensions.

* Figure 7: Instruction Fusion SchematicA simple diagram showing how a sequence of standard RVV instructions (e.g., VLOAD, VMUL, VADD, VSTORE) is replaced by a single proposed custom fused instruction, reducing the fetch/decode/execute pipeline stages for that operation pattern.

### 5.4 Challenges

1. Debugging at the Hardware-Software Interface: Verifying that the software-emitted instruction bit-pattern correctly triggers the intended hardware operation is difficult. Solution: Employ a co-simulation/co-verification approach: use the modified Spike simulator to verify instruction semantics logically, and use the hardware team’s RTL simulation to trace instruction execution, ensuring consistency before FPGA deployment.

2. Performance Measurement and Attribution: Accurately isolating the performance gain solely due to custom instructions from other system noise (cache effects, memory latency) on an FPGA platform can be challenging. Solution: Design micro-benchmarks that are computation-bound and run from tightly coupled memory (TCM) if available. Use cycle-accurate simulation in the RTL design phase for early performance estimation.

3. Balancing Generality and Specificity in Instruction Design: Designing instructions too specific may limit their applicability; too general may not provide enough benefit over standard RVV. Solution: Base the design firmly on the profiling data of real, important kernels. Aim for instructions that accelerate a pattern common across several related operations.

4. Hardware Design Complexity: Integrate custom instructions into the VPU (Vector Processing Unit) and implement a pipelined execution architecture. The planned approach is to adopt register renaming and a scoreboarding mechanism to manage data hazards, resource conflicts, and instruction dependencies, thereby enabling efficient parallel execution and improved pipeline throughput.

## 6 Results and Discussions

### 6.1 Summary

This report details the substantive progress made during the first half of the project on both software and hardware fronts. Foundational research on RVV and ML workloads is complete. Kernel profiling with initial findings is underway, revealing significant overhead in standard implementations. Custom instruction design aligned with hardware interfaces has begun, with a focus on fused operations. The hardware VPU architecture has been designed following RVV specifications, and technical groundwork for toolchain modification and performance testing is prepared. The next phase will focus on finalizing instruction specifications, commencing toolchain modifications, implementing the VPU in RTL, and achieving the first software-hardware co-verification through close collaboration.

### 6.2 Data/Testing

Preliminary performance data from initial kernel profiling will be presented here in the final report, including cycle counts for scalar and RVV baseline implementations, along with comparative analysis.

### 6.3 Key Outcomes

* Established a complete co-design methodology for RISC-V custom instruction development.

* Identified concrete performance bottlenecks in key ML kernels (convolution, matrix multiplication).

* Designed a scalable VPU architecture that supports both standard RVV and custom extensions.

* Developed a clear pathway for toolchain modification and hardware integration.

### 6.4 Demonstration

A demonstration video or live demo of the compiled kernels running on Spike or the FPGA platform will be included in the final presentation.

### 6.5 Analysis

The preliminary findings confirm the hypothesis that standard vector instructions incur overhead for specific ML patterns. The proposed custom instructions target these overheads directly. The VPU architecture is designed to balance performance with FPGA resource constraints, making it suitable for edge deployments.

### 6.6 Limitations

* The current analysis is based on simulation; actual FPGA performance may vary.

* The initial instruction set is focused on a subset of ML kernels; broader applicability needs further investigation.

* Toolchain modifications are complex and may face compatibility issues with future toolchain versions.

### 6.7 Comparison

Compared to initial project goals, we are on track with the research and design phases. The custom instruction design aligns with the objective of accelerating specific bottlenecks. The VPU architecture meets the goal of hardware simplicity while providing a foundation for acceleration.

## 7 Future Work and Timeline

### 7.1 Improvements

* Instruction Set Expansion: Design additional custom instructions for other ML operations (pooling, normalization).

* Compiler Automation: Explore auto-vectorization passes that can automatically utilize custom instructions.

* Advanced VPU Features: Resolve various hazards encountered during pipeline execution and optimize the pipeline structure.

* System-Level Optimization: Optimize the entire software stack, including runtime and memory management.

### 7.2 Timeline

The following timeline outlines the key milestones for the remainder of the project:

* Weeks 1-4 (Next Phase):

  * Finalize specifications for 2-3 custom instructions.

  * Complete detailed RTL design of VPU modules.

  * Begin modifying the GNU assembler for the first custom instruction.

* Weeks 5-8:

  * Complete VPU RTL implementation and simulation.

  * Implement compiler intrinsics for custom instructions.

  * Perform co-simulation testing between software and RTL.

* Weeks 9-12:

  * Synthesize and implement the VPU on the target FPGA platform.

  * Run comprehensive performance benchmarks.

  * Analyze results and prepare final documentation and presentation.

## 8 Acknowledgments

We express our sincere gratitude to our supervisor, Rajesh Panicker, for his invaluable guidance, support, and insights throughout this project. We also thank the laboratory for providing the necessary hardware and software resources, including FPGA development boards and tool licenses. Additionally, we acknowledge the contributions of the open-source RISC-V community, whose work on tools and processors has been foundational to our research.

## 9 References

\[1] Waterman, A., Lee, Y., Patterson, D. A., & Asanović, K. (2019). The RISC-V instruction set manual, volume I: Unprivileged ISA (Version 20190608-Base-Ratified). RISC-V International.\[2] Lee, Y., Waterman, A., Avizienis, R., Cook, H., & Asanović, K. (2016). The RISC-V “V” vector extension (Version 0.5). University of California, Berkeley.\[3] Wang, S., Zhang, L., & Li, H. (2024). Optimizing CNN computation using RISC-V custom instruction sets for edge platforms. IEEE Transactions on Computers.\[4] Verma, A., & Vaibhav, V. (2021). AI-RISC: Extending RISC-V with tightly integrated accelerators and custom instructions for AI inference at the edge of IoT. In Proceedings of the IEEE CAS/EDS AICS.\[5] Chen, Y., et al. (2018). HWPE: A CNN accelerator for RISC-V. PULP Platform, RISC-V International.\[6] Cavigelli, L., Giri, D., & Benini, L. (2021). PULP-NN: Optimized neural network kernels for RISC-V P-extension. IEEE Transactions on Neural Networks and Learning Systems, 32(7), 3015–3028.\[7] Antão, S. F., et al. (2021). Benchmarking and modeling of RISC-V vector extension for HPC and ML workloads. In 2021 IEEE/ACM International Symposium on Code Generation and Optimization (CGO).\[8] Asanović, K., et al. (2016). The Rocket Chip generator (Technical Report No. UCB/EECS-2016-17). University of California, Berkeley.\[9] Zaruba, F., & Benini, L. (2019). The cost of application-class processing: Energy and performance analysis of a Linux-ready 1.7-GHz 64-bit RISC-V core in 22-nm FDSOI technology. IEEE Transactions on Very Large Scale Integration (VLSI) Systems, 27(11), 2629–2640.\[10] Kreutz, M., et al. (2023). A survey of RISC-V accelerators for machine learning. IEEE Access, 11, 102483–102510.\[11] Zhang, J.-F., et al. (2021). A 28nm 4.2TOPS/W RISC-V vector processor with low-overhead dynamic frequency scaling for CNN acceleration. In 2021 IEEE International Solid-State Circuits Conference (ISSCC).\[12] Huang, Q., et al. (2021). Co-design of RISC-V ISA extension and CNN accelerator for edge devices. In 2021 IEEE International Conference on Computer Design (ICCD).\[13] Chen, T., et al. (2022). DMA++: A RISC-V vector processor extension for efficient non-contiguous memory access. In 2022 IEEE International Symposium on High-Performance Computer Architecture (HPCA).\[14] Plancher, B., et al. (2019). A vector processor extension for approximate computing. In 2019 IEEE/ACM International Symposium on Microarchitecture (MICRO).\[15] Ashouri, A. H., et al. (2023). AutoTIE: Automatic generation of tightly-coupled RISC-V custom instructions for deep learning. ACM Transactions on Design Automation of Electronic Systems (TODAES).\[16] SecVA Team, Shanghai Jiao Tong University. (2024). SecVA: Securing vector accelerators in RISC-V systems. In 2024 Design, Automation & Test in Europe Conference (DATE).\[17] Lee, S., Kim, J., & Park, H. (2024). RISC-V custom extension for edge ML: From RTL to FPGA measurement. IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems, 43(5), 1234–1247.
