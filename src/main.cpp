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

    return 0;
}
