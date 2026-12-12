#pragma once

#include "isa.hpp"
#include "pipeline_regs.hpp"

namespace Core {

class HazardUnit {
public:
    static void compute_forwarding(const Reg_ID_EX& id_ex,
                                   const Reg_EX_MEM& ex_mem,
                                   const Reg_MEM_WB& mem_wb,
                                   uint32_t& forwarded_val1,
                                   uint32_t& forwarded_val2,
                                   uint32_t* fwd_a_count = nullptr,
                                   uint32_t* fwd_b_count = nullptr) {
        forwarded_val1 = id_ex.val_rs1;
        forwarded_val2 = id_ex.val_rs2;

        if (!id_ex.valid) return;

        bool fwd_a = false;
        bool fwd_b = false;

        // MEM/WB Stage (older instruction)
        if (mem_wb.valid && mem_wb.ins.rd != 0) {
            uint32_t wb_val = (mem_wb.ins.opcode == Opcode::I_TYPE_LOAD) ? mem_wb.read_data : mem_wb.alu_result;
            if (mem_wb.ins.rd == id_ex.ins.rs1) {
                forwarded_val1 = wb_val;
                fwd_a = true;
            }
            if (mem_wb.ins.rd == id_ex.ins.rs2) {
                forwarded_val2 = wb_val;
                fwd_b = true;
            }
        }

        // EX/MEM Stage (newer instruction overrides MEM/WB)
        if (ex_mem.valid && ex_mem.ins.rd != 0) {
            if (ex_mem.ins.opcode == Opcode::R_TYPE ||
                ex_mem.ins.opcode == Opcode::I_TYPE_IMM ||
                ex_mem.ins.opcode == Opcode::J_TYPE_JAL) {
                if (ex_mem.ins.rd == id_ex.ins.rs1) {
                    forwarded_val1 = ex_mem.alu_result;
                    fwd_a = true;
                }
                if (ex_mem.ins.rd == id_ex.ins.rs2) {
                    forwarded_val2 = ex_mem.alu_result;
                    fwd_b = true;
                }
            }
        }

        if (fwd_a && fwd_a_count) (*fwd_a_count)++;
        if (fwd_b && fwd_b_count) (*fwd_b_count)++;
    }

    // Detects load-use RAW hazard when a load in EX/MEM (just executed in EX) targets a source reg in ID
    static bool check_load_stall(const Reg_EX_MEM& ex_mem, uint32_t next_rs1, uint32_t next_rs2) {
        if (ex_mem.valid && ex_mem.ins.opcode == Opcode::I_TYPE_LOAD && ex_mem.ins.rd != 0) {
            if (ex_mem.ins.rd == next_rs1 || ex_mem.ins.rd == next_rs2) {
                return true;
            }
        }
        return false;
    }
};

} // namespace Core
