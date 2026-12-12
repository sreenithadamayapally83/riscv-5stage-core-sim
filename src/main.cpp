#include "component.hpp"
#include "pipelined_cpu.hpp"
#include <iostream>
#include <vector>

int main() {
    std::cout << "[SIMULATOR] Launching Maximum Structural Stress Framework\n";
    Core::Memory memory(65536);

    // 4-iteration RV32I stress loop exercising RAW forwarding, load-use interlocks,
    // 2-way set-associative LRU cache evictions, and 2-bit branch predictor flushes.
    std::vector<uint8_t> stress_program = {
        0x93, 0x00, 0x40, 0x00, // 0x00: addi x1, x0, 4       (loop bound = 4)
        0x13, 0x02, 0x00, 0x00, // 0x04: addi x4, x0, 0       (i = 0)
        0x93, 0x02, 0x00, 0x08, // 0x08: addi x5, x0, 128     (stride = 128)
        0x33, 0x03, 0x42, 0x00, // 0x0C: add  x6, x4, x5      (EX/MEM forwarding on x4)
        0x23, 0x20, 0x62, 0x00, // 0x10: sw   x6, 0(x4)       (store x6 -> RAM[x4])
        0x03, 0x23, 0x02, 0x00, // 0x14: lw   x6, 0(x4)       (load into x6)
        0x33, 0x03, 0x53, 0x00, // 0x18: add  x6, x6, x5      (Load-Use stall on x6!)
        0x23, 0x20, 0x60, 0x00, // 0x1C: sw   x6, 0(x0)       (Set 0, Way 0)
        0x23, 0x20, 0x60, 0x08, // 0x20: sw   x6, 128(x0)     (Set 0, Way 1)
        0x23, 0x20, 0x60, 0x10, // 0x24: sw   x6, 256(x0)     (Set 0 -> forces LRU eviction)
        0x13, 0x02, 0x12, 0x00, // 0x28: addi x4, x4, 1       (i++)
        0x63, 0x04, 0x12, 0x00, // 0x2C: beq  x4, x1, +8      (if i == 4, exit to 0x34)
        0xe3, 0x00, 0x00, 0xfe, // 0x30: beq  x0, x0, -32     (jump back to 0x10)
        0x00, 0x00, 0x00, 0x00  // 0x34: halt
    };

    uint32_t entry_point = 0x0000;
    memory.load_binary(entry_point, stress_program);

    Core::PipelinedCPU cpu(entry_point, memory);

    std::cout << "[SIMULATOR] Commencing Cycle Trace Printing:\n";
    std::cout << "----------------------------------------------------------------\n";

    uint32_t cycle_count = 0;
    while (!cpu.is_halted() && cycle_count < 300) {
        cpu.clock_cycle();
        cycle_count++;
    }

    cpu.print_performance_metrics();
    return 0;
}
