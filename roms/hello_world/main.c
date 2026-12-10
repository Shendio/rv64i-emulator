#include <stdint.h>

void putchar(const char val);
void print(const char* val);

int main() {
    char str[] = "Hello, world!\n\0";
    print(str);
    asm volatile("ecall");
}

void putchar(const char val) {
    *(volatile uint8_t*)0x10000000 = val;
}

void print(const char* val) {
    for (const char* p = val; *p != '\0'; ++p) {
        putchar(*p);
    }
}
