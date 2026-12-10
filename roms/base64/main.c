#include <stdint.h>
#include <stdbool.h>

int strsize(char* str);
void putchar(char val);

int main() {
    const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    char text[] = "riscv64\0";
    int i = 0;
    int n = strsize(text);

    while (i < n) {
        uint8_t b1 = text[i];
        bool has_b2 = (i + 1 < n);
        bool has_b3 = (i + 2 < n);

        uint8_t b2 = has_b2 ? text[i + 1] : 0;
        uint8_t b3 = has_b3 ? text[i + 2] : 0;

        uint32_t triple = (b1 << 16) | (b2 << 8) | b3;

        uint8_t idx1 = (triple >> 18) & 0x3F;
        uint8_t idx2 = (triple >> 12) & 0x3F;
        uint8_t idx3 = (triple >> 6) & 0x3F;
        uint8_t idx4 = triple & 0x3F;

        putchar(alphabet[idx1]);
        putchar(alphabet[idx2]);

        if (has_b2) {
            putchar(alphabet[idx3]);
        } else {
            putchar('=');
        }

        if (has_b3) {
            putchar(alphabet[idx4]);
        } else {
            putchar('=');
        }

        i += 3;
    }

    putchar('\n');
    asm volatile("ecall");
}

int strsize(char* str) {
    int size = 0;
    for (const char* p = str; *p != '\0'; ++p) {
        size++;
    }
    return size;
}

void putchar(char val) {
    *(volatile uint8_t*)0x10000000 = val;
}
