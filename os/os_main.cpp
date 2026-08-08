// ============================================================================
// Xandr в ОС Foxiwium — плоский бинарь для процесса (org 0x400000, как
// kernel/userspace/shell.bin). Внутри ОС процессу доступна одна 4 КБ страница
// кода и 4 КБ стека, поэтому кадр рендерится плитками 8x8 (x18_ascii.h) и
// выводится в debug-порт ядра (syscall write -> порт 0xE9).
//
// Сборка:  g++ -ffreestanding -Os ... -c  +  ld -Ttext=0x400000 + objcopy.
// Размер держим <= 4096 байт, иначе загрузчик ядра его обрежет.
// ============================================================================

#include "../x18/x18_ascii.h"

using namespace x18;

#define SYS_WRITE 1
#define SYS_EXIT  6

// Сисколлы Foxiwium: номер в rax, аргументы rdi, rsi, rdx, r10, r8, r9.
static long x18_write(int fd, const void* buf, unsigned long len) {
    long ret;
    __asm__ volatile("syscall"
                     : "=a"(ret)
                     : "a"((long)SYS_WRITE), "D"((long)fd), "S"((long)buf),
                       "d"((long)len)
                     : "rcx", "r11", "memory");
    return ret;
}

struct Sink {
    int fd;
};

static void emit(const void* buf, int len, void* ctx) {
    Sink* k = (Sink*)ctx;
    x18_write(k->fd, buf, (unsigned long)len);
}

extern "C" void _start(void) {
    const int W = 320, H = 200;

    static const char hdr[] = "=== Xandr X18: software renderer (no GPU) ===\n";
    static const char line[] = "size 320x200 | session 0x18 | tiles 8x8\n";
    static const char ok[] = "X18 OK: checksum 0x";
    static const char nl[] = "\n";

    Sink sink;
    sink.fd = 1;

    x18_write(1, hdr, sizeof(hdr) - 1);
    x18_write(1, line, sizeof(line) - 1);

    uint32_t sum = ascii_preview(W, H, false, emit, &sink);

    x18_write(1, ok, sizeof(ok) - 1);
    char hex[9] = {0};
    for (int i = 0; i < 8; i++) {
        uint8_t nib = (uint8_t)(sum >> (28 - i * 4)) & 0xF;
        hex[i] = (nib < 10) ? ('0' + nib) : ('A' + nib - 10);
    }
    x18_write(1, hex, 8);
    x18_write(1, nl, 1);

    __asm__ volatile("syscall"
                     : : "a"((long)SYS_EXIT), "D"(0L)
                     : "rcx", "r11", "memory");
    while (1) { __asm__ volatile("hlt"); }
}
