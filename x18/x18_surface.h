#pragma once
#include "x18_core.h"

namespace x18 {

// ============================================================================
// Surface — буфер пикселей 0xAARRGGBB с собственным окном рисования.
//
// Рисование ведётся в "мировых" координатах: Surface имеет смещение (ox, oy),
// то есть буферный пиксель (bx, by) соответствует мировой точке (bx+ox, by+oy).
// Это позволяет рисовать одно и то же полноэкранное кадро в небольшой плитке
// (так сделано в OS-демо: 8x8 плитка + потоковый ASCII-вывод) и одновременно
// отдавать полный кадр на хост-рендере. Никаких выделений памяти.
// ============================================================================

struct Surface {
    uint32_t* pixels;   // буфер (должен быть выделен вызывающей стороной)
    int w, h;           // размер буфера
    int pitch;          // шаг строки в uint32
    int ox, oy;         // мировая координата верхнего левого пикселя
    int clip_x, clip_y, clip_w, clip_h; // clip-прямоугольник в мировых коорд.

    static Surface wrap(uint32_t* p, int w_, int h_, int pitch_) {
        Surface s;
        s.pixels = p;
        s.w = w_;
        s.h = h_;
        s.pitch = pitch_;
        s.ox = 0;
        s.oy = 0;
        s.reset_clip();
        return s;
    }

    // Сдвинуть окно рисования: (0,0) буфера соответствует мировой точке (x, y).
    void set_view(int x, int y) {
        ox = x;
        oy = y;
        set_clip(x, y, w, h);
    }

    // Clip задаётся в мировых координатах.
    void set_clip(int x, int y, int cw, int ch) {
        clip_x = x; clip_y = y; clip_w = cw; clip_h = ch;
    }

    void reset_clip() { set_clip(ox, oy, w, h); }

    // Попадает ли мировая точка в буфер.
    bool in_bounds(int x, int y) const {
        int bx = x - ox, by = y - oy;
        return bx >= 0 && bx < w && by >= 0 && by < h;
    }

    // Адрес пикселя для мировой точки (без проверки границ!).
    uint32_t* at(int x, int y) const {
        return pixels + (y - oy) * pitch + (x - ox);
    }

    // Залить весь буфер цветом.
    void clear(uint32_t c = 0xFF1A1A2E) {
        for (int yy = 0; yy < h; yy++) {
            uint32_t* row = pixels + yy * pitch;
            for (int xx = 0; xx < w; xx++) row[xx] = c;
        }
    }
};

} // namespace x18
