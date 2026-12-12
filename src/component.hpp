#pragma once

#include "cache.hpp"
#include <cstdint>
#include <vector>
#include <stdexcept>
#include <iostream>

namespace Core {

class RegisterFile {
private:
    uint32_t regs[32] = {0};

public:
    uint32_t read(uint8_t index) const {
        if (index >= 32) throw std::out_of_range("Register index out of bounds");
        return regs[index];
    }

    void write(uint8_t index, uint32_t value) {
        if (index >= 32) throw std::out_of_range("Register index out of bounds");
        if (index != 0) regs[index] = value;
    }

    uint32_t read_forwarded(uint8_t read_idx, uint8_t write_idx, uint32_t write_data) const {
        if (read_idx >= 32) throw std::out_of_range("Register index out of bounds");
        if (read_idx == 0) return 0;
        if (read_idx == write_idx) return write_data;
        return regs[read_idx];
    }

    void dump() const {
        std::cout << "=== REGISTER FILE STATE ===\n";
        for (int i = 0; i < 32; i += 4) {
            for (int j = 0; j < 4; ++j) {
                int reg_idx = i + j;
                std::cout << "x" << reg_idx << ": 0x" << std::hex << regs[reg_idx] << "\t";
            }
            std::cout << "\n";
        }
        std::cout << std::dec;
    }
};

class Memory {
private:
    std::vector<uint8_t> ram;
    mutable Cache core_cache;

public:
    explicit Memory(size_t size_bytes, bool cache_verbose = true) : core_cache(cache_verbose) {
        ram.resize(size_bytes, 0);
    }

    void set_cache_verbose(bool enable) { core_cache.set_verbose(enable); }

    uint32_t read_word(uint32_t address) const {
        if (address + 3 >= ram.size()) throw std::out_of_range("Memory access out of bounds");

        uint32_t cache_data = 0;
        if (core_cache.access(address, cache_data)) {
            return cache_data;
        }

        uint32_t ram_data = static_cast<uint32_t>(ram[address]) |
                           (static_cast<uint32_t>(ram[address + 1]) << 8) |
                           (static_cast<uint32_t>(ram[address + 2]) << 16) |
                           (static_cast<uint32_t>(ram[address + 3]) << 24);

        uint32_t block_base_addr = address & ~0x7U;
        uint8_t block_buffer[8];
        for (int i = 0; i < 8; ++i) {
            block_buffer[i] = ram[block_base_addr + i];
        }
        core_cache.allocate(address, block_buffer);
        return ram_data;
    }

    void write_word(uint32_t address, uint32_t value) {
        if (address + 3 >= ram.size()) throw std::out_of_range("Memory access out of bounds");

        ram[address]     = value & 0xFF;
        ram[address + 1] = (value >> 8) & 0xFF;
        ram[address + 2] = (value >> 16) & 0xFF;
        ram[address + 3] = (value >> 24) & 0xFF;

        uint32_t block_base_addr = address & ~0x7U;
        uint8_t block_buffer[8];
        for (int i = 0; i < 8; ++i) {
            block_buffer[i] = ram[block_base_addr + i];
        }
        core_cache.allocate(address, block_buffer);
    }

    void load_binary(uint32_t start_address, const std::vector<uint8_t>& binary_data) {
        if (start_address + binary_data.size() > ram.size()) throw std::runtime_error("Binary oversized");
        for (size_t i = 0; i < binary_data.size(); ++i) {
            ram[start_address + i] = binary_data[i];
        }
    }

    uint32_t cache_hits() const { return core_cache.hits(); }
    uint32_t cache_misses() const { return core_cache.misses(); }
    uint32_t cache_evictions() const { return core_cache.evictions(); }
    double cache_hit_rate() const { return core_cache.hit_rate(); }

    void print_cache_metrics() const {
        core_cache.print_stats();
    }
};

} // namespace Core
