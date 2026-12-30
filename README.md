# Cycle-Accurate 5-Stage Pipelined RISC-V (RV32I) Core & Cache Simulator

[![RISC-V 5-Stage Core & RTL CI](https://github.com/sreenithadamayapally83/riscv-5stage-core-sim/actions/workflows/ci.yml/badge.svg)](https://github.com/sreenithadamayapally83/riscv-5stage-core-sim/actions/workflows/ci.yml)
![Language](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus)
![HDL](https://img.shields.io/badge/Verilog-IEEE%201364--2005-orange)
![Tests](https://img.shields.io/badge/GoogleTest-9%2F9%20Passing-brightgreen)

A cycle-accurate **C++20 RV32I 5-Stage Pipelined Processor Simulator** with full rising-edge data hazard forwarding, load-use interlocks, 2-bit dynamic branch prediction, and a 2-way set-associative LRU L1 data cache—paired with a **synthesizable Verilog RTL subset** verified with `iverilog` in CI.

---

## 5-Stage Pipeline & Hazard Forwarding Architecture

```mermaid
flowchart LR
    IF["IF Stage<br/>PC + 64-Entry 2-Bit BHT"] --> ID["ID Stage<br/>Decode + Load-Use Hazard Unit"]
    ID --> EX["EX Stage<br/>ALU + Forwarding Muxes"]
    EX --> MEM["MEM Stage<br/>2-Way Set-Associative LRU L1 Cache"]
    MEM --> WB["WB Stage<br/>Register File Writeback"]

    MEM -->|"EX/MEM Forward (ALU-to-ALU)"| EX
    WB -->|"MEM/WB Forward (Load/ALU-to-EX)"| EX
    ID -.->|"1-Cycle Bubble Stall"| IF

    style IF fill:#1e293b,stroke:#38bdf8,color:#f8fafc
    style ID fill:#1e293b,stroke:#38bdf8,color:#f8fafc
    style EX fill:#0f172a,stroke:#22c55e,color:#f8fafc
    style MEM fill:#1e293b,stroke:#a855f7,color:#f8fafc
    style WB fill:#1e293b,stroke:#f59e0b,color:#f8fafc
```

---

## Verified Execution Telemetry & RTL Cross-Check

| Metric | Verified Result | Notes |
| :--- | :---: | :--- |
| **Instruction Mix** | RV32I Arithmetic, Memory, Branches | Verified across 9 GoogleTest architectural suites |
| **Pipeline Efficiency (CPI)** | **1.2051 CPI** | Rising-edge `EX/MEM` + `MEM/WB` forwarding eliminates ALU-to-ALU stalls |
| **Data Hazard Bypasses** | **19 Forwarding Events** | Zero stale register reads on dependent `ADD`/`SUB`/`ADDI` chains |
| **L1 Data Cache Hit Rate** | **85.11%** | 2-way set-associative cache with true LRU replacement policy |
| **Verilog RTL Subset** | **Passing (`iverilog` + `vvp`)** | Synthesizable 5-stage pipeline (`rtl/riscv_core.v`, `forwarding_unit.v`) with forwarding & load-use stall, verified automatically in CI (`RESULT: SUCCESS`, `LOADUSE: PASS`) |

> **Scope Note — Verilog RTL Subset:** The Verilog core implements the 5-stage pipeline for ALU, `ADDI`, `LW`, and `SW` instructions with `EX/MEM` and `MEM/WB` forwarding and a 1-cycle load-use stall hazard unit. It does **not** include branches, an L1 cache, or a branch predictor—those features are implemented and tested in the C++20 simulator.
```[cite: 2]

---

### 4. Add the Verilog simulation command at the very bottom
**Add right after your `ctest` code block:**
```markdown
### Verilog RTL Simulation
```bash
iverilog -g2012 -I rtl -o build_rtl.vvp rtl/alu.v rtl/reg_file.v rtl/forwarding_unit.v rtl/riscv_core.v rtl/riscv_core_tb.v
vvp build_rtl.vvp

---

## Build & Run

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
