#pragma once
#include "x18_demo.h"

namespace x18 {

// ============================================================================
// Потоковый рендер для маленького бинарника в ОС.
//
// Внутри Foxiwium процессу доступна всего одна 4 КБ страница кода/данных и
// 4 КБ стека — полноэкранный буфер туда не помещается. Поэтому сцена рисуется
// по плиткам 8x8: Surface со сдвигом окна рисования (set_view) режет полный
// кадр на кусочки, каждый усредняется в один символ ASCII-превью и сразу
// отправляется наружу (syscall write -> debug-порт ядра). Итог — тот же кадр,
// что рисует хост, но с потоковым выводом без буфера всего экрана.
// ============================================================================

// Палитра яркости (10 уровней).
static constexpr char ascii_ramp[] = " .:-=+*#%@";

// Отрисовать кадр WxH плитками и отправить символы через emit().
// Возвращает детерминированную чексумму (сумму средних цветов плиток).
inline uint32_t ascii_preview(int W, int H, bool text,
                              void (*emit)(const void*, int, void*),
                              void* ctx) {
    const int TILE = 8;
    int cols = W / TILE, rows = H / TILE;
    if (cols <= 0 || rows <= 0) return 0;

    uint32_t tile[TILE * TILE];
    uint32_t sum = 0;
    char line[cols + 2];

    for (int ty = 0; ty < rows; ty++) {
        int n = 0;
        for (int tx = 0; tx < cols; tx++) {
            Surface s = Surface::wrap(tile, TILE, TILE, TILE);
            s.set_view(tx * TILE, ty * TILE);
            Raster r(s);
            demo_scene(r, W, H, 0, text);

            uint32_t avg = r.sample_avg(tx * TILE, ty * TILE, TILE, TILE);
            sum += avg;
            int lum = ((((avg >> 16) & 255) + ((avg >> 8) & 255) + (avg & 255))) / 3;
            int idx = lum * 9 / 255;
            if (idx < 0) idx = 0; else if (idx > 9) idx = 9;
            line[n++] = ascii_ramp[idx];
        }
        line[n++] = '\n';
        emit(line, n, ctx);
    }
    return sum;
}

} // namespace x18
