#include <gtest/gtest.h>
#include <vector>
#include "isa.hpp"
#include "component.hpp"
#include "cpu.hpp"
#include "pipelined_cpu.hpp"

using namespace Core;

static uint32_t encode_r(uint32_t funct7, uint32_t rs2, uint32_t rs1, uint32_t funct3, uint32_t rd) {
    return (funct7 << 25) | (rs2 << 20) | (rs1 << 15) | (funct3 << 12) | (rd << 7) | 0x33u;
}

static uint32_t encode_i(int32_t imm, uint32_t rs1, uint32_t funct3, uint32_t rd, uint32_t opcode = 0x13u) {
    return ((static_cast<uint32_t>(imm) & 0xFFFu) << 20) | (rs1 << 15) | (funct3 << 12) | (rd << 7) | opcode;
}

static uint32_t encode_s(int32_t imm, uint32_t rs2, uint32_t rs1, uint32_t funct3 = Funct3::SW) {
    uint32_t uimm = static_cast<uint32_t>(imm);
    return (((uimm >> 5) & 0x7Fu) << 25) | (rs2 << 20) | (rs1 << 15) | (funct3 << 12) | ((uimm & 0x1Fu) << 7) | 0x23u;
}

static void push_word(std::vector<uint8_t>& bin, uint32_t word) {
    bin.push_back(word & 0xFFu);
    bin.push_back((word >> 8) & 0xFFu);
    bin.push_back((word >> 16) & 0xFFu);
    bin.push_back((word >> 24) & 0xFFu);
}

TEST(PipelineHazardTest, BackToBackRAWHazardResolvedViaForwardingWithoutStalls) {
    std::vector<uint8_t> prog;
    push_word(prog, encode_i(10, 0, Funct3::ADD_SUB, 1));          // addi x1, x0, 10
    push_word(prog, encode_i(25, 0, Funct3::ADD_SUB, 2));          // addi x2, x0, 25
    push_word(prog, encode_r(Funct7::BASE, 2, 1, Funct3::ADD_SUB, 3)); // add x3, x1, x2 (EX/MEM + MEM/WB fwd)
    push_word(prog, encode_r(Funct7::ALT, 1, 3, Funct3::ADD_SUB, 4));  // sub x4, x3, x1 (EX/MEM fwd)
    push_word(prog, 0x00000000u);

    Memory mem(4096, false);
    mem.load_binary(0, prog);

    PipelinedCPU cpu(0, mem, false);
    while (!cpu.is_halted() && cpu.cycles() < 50) {
        cpu.clock_cycle();
    }

    EXPECT_TRUE(cpu.is_halted());
    EXPECT_EQ(cpu.get_regs().read(3), 35u);
    EXPECT_EQ(cpu.get_regs().read(4), 25u);
    EXPECT_EQ(cpu.stalls(), 0u);
    EXPECT_GT(cpu.forward_a() + cpu.forward_b(), 0u);
}

TEST(PipelineHazardTest, LoadUseDependencyInsertsSingleCycleStallAndComputesExactSum) {
    std::vector<uint8_t> prog;
    push_word(prog, encode_i(42, 0, Funct3::ADD_SUB, 1));          // addi x1, x0, 42
    push_word(prog, encode_s(256, 1, 0));                          // sw x1, 256(x0)
    push_word(prog, encode_i(256, 0, Funct3::LW, 2, 0x03u));       // lw x2, 256(x0)
    push_word(prog, encode_i(8, 2, Funct3::ADD_SUB, 3));           // addi x3, x2, 8 (Load-Use hazard on x2!)
    push_word(prog, 0x00000000u);

    Memory mem(4096, false);
    mem.load_binary(0, prog);

    PipelinedCPU cpu(0, mem, false);
    while (!cpu.is_halted() && cpu.cycles() < 50) {
        cpu.clock_cycle();
    }

    EXPECT_TRUE(cpu.is_halted());
    EXPECT_EQ(cpu.get_regs().read(2), 42u);
    EXPECT_EQ(cpu.get_regs().read(3), 50u);
    EXPECT_EQ(cpu.stalls(), 1u);
}

TEST(PipelineHazardTest, ZeroRegisterLoadDoesNotTriggerFalseStallOrWrite) {
    std::vector<uint8_t> prog;
    push_word(prog, encode_i(99, 0, Funct3::ADD_SUB, 1));          // addi x1, x0, 99
    push_word(prog, encode_s(256, 1, 0));                          // sw x1, 256(x0)
    push_word(prog, encode_i(256, 0, Funct3::LW, 0, 0x03u));       // lw x0, 256(x0) -> x0 must stay 0!
    push_word(prog, encode_i(5, 0, Funct3::ADD_SUB, 2));           // addi x2, x0, 5 -> must NOT stall!
    push_word(prog, 0x00000000u);

    Memory mem(4096, false);
    mem.load_binary(0, prog);

    PipelinedCPU cpu(0, mem, false);
    while (!cpu.is_halted() && cpu.cycles() < 50) {
        cpu.clock_cycle();
    }

    EXPECT_EQ(cpu.get_regs().read(0), 0u);
    EXPECT_EQ(cpu.get_regs().read(2), 5u);
    EXPECT_EQ(cpu.stalls(), 0u);
}

TEST(PipelineHazardTest, BranchTakenFlushesSpeculativeInstructionsAndMatchesGoldenCPU) {
    // beq x1, x1, +8 skips the poison addi x5, x0, 999 instruction
    std::vector<uint8_t> prog;
    push_word(prog, encode_i(7, 0, Funct3::ADD_SUB, 1));           // 0x00: addi x1, x0, 7
    push_word(prog, 0x00108463u);                                  // 0x04: beq x1, x1, +8 (jumps to 0x0C)
    push_word(prog, encode_i(999, 0, Funct3::ADD_SUB, 5));         // 0x08: addi x5, x0, 999 (must be flushed!)
    push_word(prog, encode_i(123, 0, Funct3::ADD_SUB, 6));         // 0x0C: addi x6, x0, 123
    push_word(prog, 0x00000000u);                                  // 0x10: halt

    Memory pipe_mem(4096, false);
    pipe_mem.load_binary(0, prog);
    PipelinedCPU pipe_cpu(0, pipe_mem, false);
    while (!pipe_cpu.is_halted() && pipe_cpu.cycles() < 50) {
        pipe_cpu.clock_cycle();
    }

    Memory golden_mem(4096, false);
    golden_mem.load_binary(0, prog);
    CPU golden_cpu(0, golden_mem);
    while (!golden_cpu.is_halted()) {
        golden_cpu.step();
    }

    EXPECT_EQ(pipe_cpu.get_regs().read(5), 0u);
    EXPECT_EQ(pipe_cpu.get_regs().read(6), 123u);
    EXPECT_EQ(pipe_cpu.flushes(), 1u);

    for (uint8_t r = 0; r < 32; ++r) {
        EXPECT_EQ(pipe_cpu.get_regs().read(r), golden_cpu.get_regs().read(r)) << "Mismatch at x" << int(r);
    }
}
