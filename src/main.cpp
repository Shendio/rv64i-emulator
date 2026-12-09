#include <print>
#include <cstdint>
#include <cstddef>
#include <array>

constexpr uint64_t BASE_ADDRESS = 0x80000000;
constexpr size_t RAM_SIZE = 16 * 1024 * 1024;

struct CPU {
    std::array<uint64_t, 32> reg{};
    uint64_t pc = BASE_ADDRESS;
};

int main() {
    std::println("Hello world!");
    return 0;
}
