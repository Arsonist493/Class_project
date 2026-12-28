#include <stdint.h>
#include <stddef.h>

volatile uint16_t *vga_buffer = (uint16_t *)0xB8000;
const int VGA_COLS = 80;
const int VGA_ROWS = 25;
int cursor_row = 0;
int cursor_col = 0;

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static void get_cpu_vendor(char *vendor) {
    uint32_t ebx, ecx, edx;
    __asm__ volatile (
        "cpuid"
        : "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(0)
    );
    for (int i = 0; i < 4; i++) {
        vendor[i]     = (char)((ebx >> (i * 8)) & 0xFF);
        vendor[i + 4] = (char)((edx >> (i * 8)) & 0xFF);
        vendor[i + 8] = (char)((ecx >> (i * 8)) & 0xFF);
    }
    vendor[12] = '\0';
}

void clear_screen(uint8_t color) {
    uint16_t blank = ((uint16_t)color << 8) | ' ';
    for (int i = 0; i < VGA_COLS * VGA_ROWS; i++) {
        vga_buffer[i] = blank;
    }
    cursor_row = 0;
    cursor_col = 0;
}

void putchar(char c, uint8_t color) {
    if (c == '\n') {
        cursor_col = 0;
        cursor_row++;
    } else if (c == '\b') {
        if (cursor_col > 0) {
            cursor_col--;
            vga_buffer[cursor_row * VGA_COLS + cursor_col] = ((uint16_t)color << 8) | ' ';
        }
    } else {
        vga_buffer[cursor_row * VGA_COLS + cursor_col] = ((uint16_t)color << 8) | c;
        cursor_col++;
        if (cursor_col >= VGA_COLS) {
            cursor_col = 0;
            cursor_row++;
        }
    }
    if (cursor_row >= VGA_ROWS) {
        clear_screen(0x0F);
    }
}

void print_str(const char *str, uint8_t color) {
    for (size_t i = 0; str[i] != '\0'; i++) {
        putchar(str[i], color);
    }
}

const char scancode_table[58] = {
    0,  0, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0, 'a','s','d','f','g','h','j','k','l',';','\'','`', 0,
    '\\','z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' '
};

void kernel_main(void) {
    clear_screen(0x0F); 

    print_str("====================================================\n", 0x0B);
    print_str("   x86-64 Assembly + C Mini Isletim Sistemi :3  \n", 0x0E);
    print_str("====================================================\n\n", 0x0B);

    print_str("[OK] 64-bit Long Mode aktif edildi.\n", 0x0A);

    char cpu_vendor[13];
    get_cpu_vendor(cpu_vendor);
    print_str("[OK] Islemci Ureticisi (CPUID): ", 0x0A);
    print_str(cpu_vendor, 0x0F);
    print_str("\n\nKlavyeden bir seyler yazmayi deneyin:\n> ", 0x07);

    while (1) {
        if (inb(0x64) & 1) {
            uint8_t scancode = inb(0x60);
            if (scancode < 58 && scancode_table[scancode] != 0) {
                putchar(scancode_table[scancode], 0x0F);
            }
        }
    }
}