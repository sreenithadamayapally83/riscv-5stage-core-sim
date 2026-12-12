#include <gtest/gtest.h>
#include <vector>
#include "isa.hpp"
#include "decoder.hpp"
#include "cache.hpp"
#include "component.hpp"
#include "predictor.hpp"

using namespace Core;

// Helper encoders for RV32I instructions
static uint32_t encode_r(uint32_t funct7, uint32_t rs2, uint32_t rs1, uint32_t funct3, uint32_t rd) {
    return (funct7 << 25) | (rs2 << 20) | (rs1 << 15) | (funct3 << 12) | (rd << 7) | 0x33u;
}

static uint32_t encode_i(int32_t imm, uint32_t rs1, uint32_t funct3, uint32_t rd, uint32_t opcode = 0x13u) {
    return ((static_cast<uint32_t>(imm) & 0xFFFu) << 20) | (rs1 << 15) | (funct3 << 12) | (rd << 7) | opcode;
}

TEST(DecoderTest, DecodesRTypeAndNegativeSignExtendedImmediates) {
    // sub x5, x6, x7
    uint32_t raw_sub = encode_r(Funct7::ALT, 7, 6, Funct3::ADD_SUB, 5);
    Instruction sub_ins = Decoder::decode(raw_sub);
    EXPECT_EQ(sub_ins.opcode, Opcode::R_TYPE);
    EXPECT_EQ(sub_ins.rd, 5u);
    EXPECT_EQ(sub_ins.rs1, 6u);
    EXPECT_EQ(sub_ins.rs2, 7u);
    EXPECT_EQ(sub_ins.funct7, Funct7::ALT);

    // addi x3, x4, -16
    uint32_t raw_addi = encode_i(-16, 4, Funct3::ADD_SUB, 3);
    Instruction addi_ins = Decoder::decode(raw_addi);
    EXPECT_EQ(addi_ins.opcode, Opcode::I_TYPE_IMM);
    EXPECT_EQ(addi_ins.rd, 3u);
    EXPECT_EQ(addi_ins.rs1, 4u);
    EXPECT_EQ(addi_ins.imm, -16);
}

TEST(DecoderTest, DecodesNegativeBranchOffsetCorrectly) {
    // beq x4, x1, -28 (from main.cpp loop: 0xfe1206e3)
    Instruction beq_ins = Decoder::decode(0xfe1206e3u);
    EXPECT_EQ(beq_ins.opcode, Opcode::B_TYPE_BRANCH);
    EXPECT_EQ(beq_ins.rs1, 4u);
    EXPECT_EQ(beq_ins.rs2, 1u);
    EXPECT_EQ(beq_ins.imm, -20);
}

TEST(CacheTest, TwoWaySetAssociativeHitMissAndLRUEviction) {
    Cache cache(false);
    uint8_t blk0[8] = {0x11, 0x22, 0x33, 0x44, 0, 0, 0, 0};
    uint8_t blk1[8] = {0x55, 0x66, 0x77, 0x88, 0, 0, 0, 0};
    uint8_t blk2[8] = {0xAA, 0xBB, 0xCC, 0xDD, 0, 0, 0, 0};

    // Addresses 0, 128, and 256 all map to Set 0 (bits [6:3] == 0)
    uint32_t out = 0;
    EXPECT_FALSE(cache.access(0, out));
    cache.allocate(0, blk0);

    EXPECT_FALSE(cache.access(128, out));
    cache.allocate(128, blk1);

    // Touch addr 0 so addr 128 becomes the LRU victim in Set 0
    EXPECT_TRUE(cache.access(0, out));
    EXPECT_EQ(out, 0x44332211u);

    // Allocate addr 256 -> must evict addr 128 (LRU), keeping addr 0 resident
    EXPECT_FALSE(cache.access(256, out));
    cache.allocate(256, blk2);
    EXPECT_EQ(cache.evictions(), 1u);

    EXPECT_TRUE(cache.access(0, out));
    EXPECT_EQ(out, 0x44332211u);
    EXPECT_FALSE(cache.access(128, out));
}

TEST(CacheTest, RejectsUnalignedCrossBoundaryAccess) {
    Cache cache(false);
    uint32_t out = 0;
    EXPECT_THROW(cache.access(6, out), std::out_of_range);
}

TEST(PredictorTest, SaturatingTwoBitStateMachineTransitions) {
    BranchPredictor bp;
    const uint32_t pc = 0x28;

    // Initial state = 1 (Weakly Not Taken)
    EXPECT_FALSE(bp.predict(pc));
    bp.update(pc, true);  // -> 2 (Weakly Taken)
    EXPECT_TRUE(bp.predict(pc));
    bp.update(pc, true);  // -> 3 (Strongly Taken)
    bp.update(pc, true);  // Saturates at 3
    EXPECT_TRUE(bp.predict(pc));

    bp.update(pc, false); // -> 2 (Still Taken)
    EXPECT_TRUE(bp.predict(pc));
    bp.update(pc, false); // -> 1 (Weakly Not Taken)
    EXPECT_FALSE(bp.predict(pc));
}
