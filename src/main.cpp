#include <print>
#include <cstdint>
#include <cstddef>
#include <array>
#include <memory>
#include <span>
#include <filesystem>
#include <fstream>

constexpr uint64_t BASE_ADDRESS = 0x80000000;
constexpr size_t RAM_SIZE = 16 * 1024 * 1024;

struct CPU {
    std::array<uint64_t, 32> reg{};
    uint64_t pc = BASE_ADDRESS;
};

uint8_t read8(const std::unique_ptr<uint8_t[]>& ram, uint64_t addr) {
    return ram[addr - BASE_ADDRESS];
}

uint16_t read16(const std::unique_ptr<uint8_t[]>& ram, uint64_t addr) {
    size_t i = addr - BASE_ADDRESS;
    return static_cast<uint16_t>(ram[i]) | static_cast<uint16_t>(ram[i + 1]) << 8;
}

uint32_t read32(const std::unique_ptr<uint8_t[]>& ram, uint64_t addr) {
    size_t i = addr - BASE_ADDRESS;
    return static_cast<uint32_t>(ram[i])
        | static_cast<uint32_t>(ram[i + 1]) << 8
        | static_cast<uint32_t>(ram[i + 2]) << 16
        | static_cast<uint32_t>(ram[i + 3]) << 24;
}

uint64_t read64(const std::unique_ptr<uint8_t[]>& ram, uint64_t addr) {
    return static_cast<uint64_t>(read32(ram, addr)) | static_cast<uint64_t>(read32(ram, addr + 4)) << 32;
}

void write8(const std::unique_ptr<uint8_t[]>& ram, uint64_t addr, uint8_t val) {
    if (addr == 0x10000000) {
        std::print("{}", static_cast<char>(val));
        return;
    }
    size_t i = addr - BASE_ADDRESS;
    ram[i] = val;
}

void write16(const std::unique_ptr<uint8_t[]>& ram, uint64_t addr, uint16_t val) {
    size_t i = addr - BASE_ADDRESS;
    ram[i] = static_cast<uint8_t>(val);
    ram[i + 1] = static_cast<uint8_t>(val >> 8);
}

void write32(const std::unique_ptr<uint8_t[]>& ram, uint64_t addr, uint32_t val) {
    size_t i = addr - BASE_ADDRESS;
    ram[i] = static_cast<uint8_t>(val);
    ram[i + 1] = static_cast<uint8_t>(val >> 8);
    ram[i + 2] = static_cast<uint8_t>(val >> 16);
    ram[i + 3] = static_cast<uint8_t>(val >> 24);
}

void write64(const std::unique_ptr<uint8_t[]>& ram, uint64_t addr, uint64_t val) {
    write32(ram, addr, static_cast<uint32_t>(val));
    write32(ram, addr + 4, static_cast<uint32_t>(val >> 32));
}

int main(int argc, char** argv) {
    auto args = std::span(argv, argc);
    if (args.size() < 2) {
        std::println(stderr, "Failed to provide ROM path, exiting.");
        return 1;
    }

    std::filesystem::path rom_path = args[1];

    CPU cpu;
    std::unique_ptr<uint8_t[]> ram = std::make_unique<uint8_t[]>(RAM_SIZE);
    std::println("{}", rom_path.string());

    std::ifstream rom_file(rom_path, std::ios::binary);
    if (!rom_file.is_open()) {
        std::println(stderr, "Failed to open ROM file, exiting.");
        return 1;
    }

    auto file_size = std::filesystem::file_size(rom_path);
    for (size_t i = 0; i < file_size; ++i) {
        ram[i] = static_cast<uint8_t>(rom_file.get());
    }

    // setup x2 register (stack pointer)
    cpu.reg[2] = BASE_ADDRESS + RAM_SIZE;

    while(true) {
        uint32_t inst = read32(ram, cpu.pc);
        uint64_t next_pc = cpu.pc + 4;

        uint32_t opcode = inst & 0x7F;
        uint32_t rd = (inst >> 7) & 0x1F;
        uint32_t funct3 = (inst >> 12) & 0x07;
        uint32_t rs1 = (inst >> 15) & 0x1F;
        uint32_t rs2 = (inst >> 20) & 0x1F;
        uint32_t funct7 = (inst >> 25) & 0x7F;


        int64_t imm_i = static_cast<int64_t>(static_cast<uint64_t>(inst >> 20) << 52) >> 52;

        uint32_t raw_s = (inst >> 25) << 5 | ((inst >> 7) & 0x1F);
        int64_t imm_s = static_cast<int64_t>(static_cast<uint64_t>(raw_s) << 52) >> 52;

        uint32_t raw_b = (inst >> 31) << 12 | ((inst >> 7) & 0x1) << 11 | ((inst >> 25) & 0x3F) << 5 | ((inst >> 8) & 0x0F) << 1;
        int64_t imm_b = static_cast<int64_t>(static_cast<uint64_t>(raw_b) << 51) >> 51;

        uint32_t raw_u = (inst >> 12) << 12;
        int64_t imm_u = static_cast<int64_t>(static_cast<uint64_t>(raw_u) << 32) >> 32;

        uint32_t raw_j = (inst >> 31) << 20 | ((inst >> 12) & 0xFF) << 12 | ((inst >> 20) & 0x1) << 11 | ((inst >> 21) & 0x3FF) << 1;
        int64_t imm_j = static_cast<int64_t>(static_cast<uint64_t>(raw_j) << 43) >> 43;

        uint64_t load_addr = cpu.reg[rs1] + imm_i;
        uint64_t store_addr = cpu.reg[rs1] + imm_s;
        uint64_t jump_target = (cpu.reg[rs1] + imm_i) & ~1;

        switch (opcode) {
            case 0x37:
                cpu.reg[rd] = imm_u;
                break;
            case 0x17:
                cpu.reg[rd] = cpu.pc + imm_u;
                break;
            case 0x13:
                switch (funct3) {
                    case 0x0:
                        cpu.reg[rd] = cpu.reg[rs1] + imm_i;
                        break;
                    case 0x1:
                        if (inst >> 26 == 0x00) {
                            cpu.reg[rd] = cpu.reg[rs1] << (imm_i & 0x3F);
                        }
                        break;
                    case 0x2:
                        cpu.reg[rd] = static_cast<int64_t>(cpu.reg[rs1]) < imm_i ? 1 : 0;
                        break;
                    case 0x3:
                        cpu.reg[rd] = cpu.reg[rs1] < static_cast<uint64_t>(imm_i) ? 1 : 0;
                        break;
                    case 0x4:
                        cpu.reg[rd] = cpu.reg[rs1] ^ imm_i;
                        break;
                    case 0x5:
                        if (inst >> 26 == 0x00) {
                            cpu.reg[rd] = cpu.reg[rs1] >> (imm_i & 0x3F);
                        } else if (inst >> 26 == 0x10) {
                            cpu.reg[rd] = static_cast<int64_t>(cpu.reg[rs1]) >> (imm_i & 0x3F);
                        }
                        break;
                    case 0x6:
                        cpu.reg[rd] = cpu.reg[rs1] | imm_i;
                        break;
                    case 0x7:
                        cpu.reg[rd] = cpu.reg[rs1] & imm_i;
                        break;
                }
                break;
            case 0x33:
                switch (funct3) {
                    case 0x0:
                        if (funct7 == 0x0) {
                            cpu.reg[rd] = cpu.reg[rs1] + cpu.reg[rs2];
                        } else if (funct7 == 0x20) {
                            cpu.reg[rd] = cpu.reg[rs1] - cpu.reg[rs2];
                        }
                        break;
                    case 0x1:
                        cpu.reg[rd] = cpu.reg[rs1] << (cpu.reg[rs2] & 0x3F);
                        break;
                    case 0x2:
                        cpu.reg[rd] = static_cast<int64_t>(cpu.reg[rs1]) < static_cast<int64_t>(cpu.reg[rs2]) ? 1 : 0;
                        break;
                    case 0x3:
                        cpu.reg[rd] = cpu.reg[rs1] < cpu.reg[rs2] ? 1 : 0;
                        break;
                    case 0x4:
                        cpu.reg[rd] = cpu.reg[rs1] ^ cpu.reg[rs2];
                        break;
                    case 0x5:
                        if (funct7 == 0x0) {
                            cpu.reg[rd] = cpu.reg[rs1] >> (cpu.reg[rs2] & 0x3F);
                        } else if (funct7== 0x20) {
                            cpu.reg[rd] = static_cast<int64_t>(cpu.reg[rs1]) >> (cpu.reg[rs2] & 0x3F);
                        }
                        break;
                    case 0x6:
                        cpu.reg[rd] = cpu.reg[rs1] | cpu.reg[rs2];
                        break;
                    case 0x7:
                        cpu.reg[rd] = cpu.reg[rs1] & cpu.reg[rs2];
                        break;
                }
                break;
            case 0x0F:
                break;
            case 0x73:
                //return exit code from rv64i program
                return cpu.reg[11];
            case 0x03:
                switch (funct3) {
                    case 0x0:
                        cpu.reg[rd] = static_cast<int64_t>(static_cast<int8_t>(read8(ram, load_addr)));
                        break;
                    case 0x1:
                        cpu.reg[rd] = static_cast<int64_t>(static_cast<int16_t>(read16(ram, load_addr)));
                        break;
                    case 0x2:
                        cpu.reg[rd] = static_cast<int64_t>(static_cast<int32_t>(read32(ram, load_addr)));
                        break;
                    case 0x3:
                        cpu.reg[rd] = read64(ram, load_addr);
                        break;
                    case 0x4:
                        cpu.reg[rd] = read8(ram, load_addr);
                        break;
                    case 0x5:
                        cpu.reg[rd] = read16(ram, load_addr);
                        break;
                    case 0x6:
                        cpu.reg[rd] = read32(ram, load_addr);
                        break;
                }
                break;
            case 0x23:
                switch (funct3) {
                    case 0x0:
                        write8(ram, store_addr, cpu.reg[rs2]);
                        break;
                    case 0x1:
                        write16(ram, store_addr, cpu.reg[rs2]);
                        break;
                    case 0x2:
                        write32(ram, store_addr, cpu.reg[rs2]);
                        break;
                    case 0x3:
                        write64(ram, store_addr, cpu.reg[rs2]);
                        break;
                }
                break;
            case 0x6F:
                cpu.reg[rd] = next_pc;
                next_pc = cpu.pc + imm_j;
                break;
            case 0x67:
                cpu.reg[rd] = next_pc;
                next_pc = jump_target;
                break;
            case 0x63:
                switch (funct3) {
                    case 0x0:
                        if (cpu.reg[rs1] == cpu.reg[rs2]) next_pc = cpu.pc + imm_b;
                        break;
                    case 0x1:
                        if (cpu.reg[rs1] != cpu.reg[rs2]) next_pc = cpu.pc + imm_b;
                        break;
                    case 0x4:
                        if (static_cast<int64_t>(cpu.reg[rs1]) < static_cast<int64_t>(cpu.reg[rs2])) next_pc = cpu.pc + imm_b;
                        break;
                    case 0x5:
                        if (static_cast<int64_t>(cpu.reg[rs1]) >= static_cast<int64_t>(cpu.reg[rs2])) next_pc = cpu.pc + imm_b;
                        break;
                    case 0x6:
                        if (cpu.reg[rs1] < cpu.reg[rs2]) next_pc = cpu.pc + imm_b;
                        break;
                    case 0x7:
                        if (cpu.reg[rs1] >= cpu.reg[rs2]) next_pc = cpu.pc + imm_b;
                        break;
                }
                break;
            case 0x1B:
                switch (funct3) {
                    case 0x0:
                        cpu.reg[rd] = static_cast<int64_t>(static_cast<int32_t>(cpu.reg[rs1] + imm_i));
                        break;
                    case 0x1:
                        cpu.reg[rd] = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(cpu.reg[rs1]) << (imm_i & 0x1F)));
                        break;
                    case 0x5:
                        if (funct7 == 0x0) {
                            cpu.reg[rd] = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(cpu.reg[rs1]) >> (imm_i & 0x1F)));
                        } else if (funct7 == 0x20) {
                            cpu.reg[rd] = static_cast<int64_t>(static_cast<int32_t>(cpu.reg[rs1]) >> (imm_i & 0x1F));
                        }
                        break;
                }
                break;
            case 0x3B:
                switch (funct3) {
                    case 0x0:
                        if (funct7 == 0x0) {
                            cpu.reg[rd] = static_cast<int64_t>(static_cast<int32_t>(cpu.reg[rs1] + cpu.reg[rs2]));
                        } else if (funct7 == 0x20) {
                            cpu.reg[rd] = static_cast<int64_t>(static_cast<int32_t>(cpu.reg[rs1] - cpu.reg[rs2]));
                        }
                        break;
                    case 0x1:
                        cpu.reg[rd] = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(cpu.reg[rs1]) << (cpu.reg[rs2] & 0x1F)));
                        break;
                    case 0x5:
                        if (funct7 == 0x0) {
                            cpu.reg[rd] = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(cpu.reg[rs1]) >> (cpu.reg[rs2] & 0x1F)));
                        } else if (funct7 == 0x20) {
                            cpu.reg[rd] = static_cast<int64_t>(static_cast<int32_t>(cpu.reg[rs1]) << (cpu.reg[rs2] & 0x1F));
                        }
                        break;
                }
                break;
        }
        cpu.reg[0] = 0;
        cpu.pc = next_pc;
    }

    return 0;
}
