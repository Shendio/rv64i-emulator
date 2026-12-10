#include <stdint.h>

void putchar(char val);

int main() {
    uint64_t state = 1u << 31;
    for (int i = 0; i < 32; ++i) {
        for (int j = 64; j--;) {
            putchar((state >> j) & 1 ? '0' : '.');
        }
        putchar('\n');
        state = (state >> 1) ^ (state | state << 1);
    }
    asm volatile("ecall");
}

void putchar(char val) {
    *(volatile uint8_t*)0x10000000 = val;
}
