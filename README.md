# Dual-Layer 5-Stage Pipelined RISC-V (RV32I) Processor Core & Verification Subsystem

[![RISC-V 5-Stage Core & RTL CI](https://github.com/sreenithadamayapally83/riscv-5stage-core-sim/actions/workflows/ci.yml/badge.svg)](https://github.com/sreenithadamayapally83/riscv-5stage-core-sim/actions/workflows/ci.yml)
![Language](https://img.shields.io/badge/C%2B%2B-20-blue)
![HDL](https://img.shields.io/badge/Verilog-IEEE%201364--2005-orange)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-lightgrey)

A cycle-accurate **5-stage pipelined RISC-V (RV32I subset) processor simulator** in modern C++20 paired with a **synthesizable Verilog RTL core** (`rtl/`), featuring full `EX/MEM` and `MEM/WB` hazard forwarding, load-use pipeline interlocks, a 64-entry 2-bit saturating branch predictor, and a 2-way set-associative L1 cache with LRU replacement.

---


## Hardware Architecture & Pipeline Stages

```text
       +--------+      +--------+      +--------+      +--------+      +--------+
 PC -> | Fetch  | ---> | Decode | ---> | Execute| ---> | Memory | ---> |Writeback|
       |  (IF)  |      |  (ID)  |      |  (EX)  |      | (MEM)  |      |  (WB)   |
       +--------+      +--------+      +--------+      +--------+      +--------+
           |               |               ^               |                |
           |               v               |               v                |
           |       +---------------+       |       +---------------+        |
           +-----> |2-Bit BHT Pred.| ------+       | 2-Way L1 Cache|        |
                   +---------------+               +---------------+        |
                           ^                                                |
                           +-------- EX/MEM & MEM/WB Forwarding Paths ------+
```

| Subsystem | Specification | Implementation Details |
| :--- | :--- | :--- |
| **ISA Subset** | RV32I | `ADD`, `SUB`, `AND`, `OR`, `XOR`, `ADDI`, `LW`, `SW`, `BEQ`, `JAL` |
| **Pipeline** | 5-Stage Synchronous | Rising-edge `IF/ID`, `ID/EX`, `EX/MEM`, `MEM/WB` latch snapshots |
| **Hazard Unit** | Forwarding + Interlock | `EX/MEM -> EX` & `MEM/WB -> EX` bypasses; 1-cycle stall on `LW` RAW hazards |
| **Branch Predictor** | 2-Bit Saturating BHT | 64-entry Branch History Table with `EX`-stage misprediction flush |
| **L1 Cache** | 2-Way Set-Associative | 256B capacity (16 sets x 2 ways x 8B lines), Write-Through, LRU eviction |
| **RTL Layer** | Verilog (`rtl/`) | Modular `alu.v`, `reg_file.v`, `forwarding_unit.v`, `riscv_core.v`, `riscv_core_tb.v` |

---


## Verified Stress-Loop Benchmark Metrics

Executed on the 4-iteration structural stress workload (`src/main.cpp`) exercising back-to-back RAW hazards, load-use dependencies, set-0 cache thrashing, and loop branch prediction:

| Metric | Measured Result |
| :--- | :---: |
| **Total Execution Cycles** | **47** |
| **Instructions Retired** | **39** |
| **Pipeline CPI** | **1.2051** |
| **Forwarding Unit Bypasses (`rs1` / `rs2`)** | **19** (9 `rs1` + 10 `rs2`) |
| **Load-Use Hazard Stalls Inserted** | **4** |
| **Control Hazard Pipeline Flushes** | **2** |
| **L1 Cache Hits / Misses** | **40 Hits / 7 Misses (85.11% Hit Rate)** |
| **L1 Cache LRU Evictions** | **10** |

---


## Build, Test & Verification

### C++20 Simulator & GoogleTest Suite (9 Tests)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/riscv_sim
```

### Bugs Found & Fixed During Verification
1. **Rising-Edge Pipeline Latch Snapshot (`pipelined_cpu.hpp`):** Snapshotted `prev_ex_mem` and `prev_mem_wb` at the rising clock edge before backward stage updates so back-to-back `EX/MEM` forwarding and load-use stalls execute deterministically.
2. **Zero-Register (`x0`) Interlock Guard (`hazard_unit.hpp`):** Prevented false load-use stalls when `LW` targets hardwired zero register `x0`.
3. **Cache Line Boundary Guard (`cache.hpp`):** Added explicit bounds checking (`offset > 4`) prior to 32-bit word reconstruction across 8-byte cache lines.

