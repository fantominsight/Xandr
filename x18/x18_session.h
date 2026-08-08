#pragma once
#include "x18_raster.h"

namespace x18 {

// ============================================================================
// X18 Session — композитор сессии типа X18.
//
// Кадр собирается в "композиционный буфер" (comp) слой за слоем:
//   frame_begin()  — заливаем фон;
//   layer()        — добавляем полупрозрачное окно/панель поверх;
//   end()          — выводим результат на экранную поверхность out.
//
// Движок отслеживает dirty-регион и при end() копирует на экран только его
// (экономия на медленных/старых видеокартах: не перерисовывается весь кадр).
// Буферы передаёт вызывающая сторона — аллокаций внутри нет.
// ============================================================================

struct Layer {
    int x, y, w, h;          // окно/панель в мировых координатах
    int radius;              // радиус скругления углов
    int border_w;            // ширина рамки (0 = без рамки)
    uint8_t alpha;           // непрозрачность тела слоя (0..255)
    Color body;              // цвет тела
    Color border;            // цвет рамки
    void (*paint)(Raster&, int x, int y, int w, int h); // опциональный контент
};

struct Session {
    uint32_t type;           // всегда SESSION_X18
    int width, height;       // логический размер кадра (мировые координаты)
    Surface comp;            // композиционный буфер
    Surface* out;            // экранная поверхность (задаётся в frame_begin)
    Rect dirty;
    bool dirty_enabled;

    void init(uint32_t* pixels, int w, int h, int pitch) {
        type = SESSION_X18;
        width = w;
        height = h;
        comp = Surface::wrap(pixels, w, h, pitch);
        out = nullptr;
        dirty_enabled = true;
        dirty = Rect{0, 0, w, h};
    }

    // Начать кадр: залить фон и привязать экранную поверхность.
    void frame_begin(Surface& output, Color bg) {
        out = &output;
        Raster r(comp);
        r.fill(0, 0, width, height, bg);
        dirty = Rect{0, 0, width, height};
    }

    // Слой с полноценным скруглённым полупрозрачным телом + рамка + контент.
    void layer(const Layer& l) {
        Raster r(comp);

        if (l.alpha != 0) {
            Color body = l.body;
            body.a = l.alpha;
            if (l.radius > 0) {
                r.fill_round_alpha(l.x, l.y, l.w, l.h, l.radius, body);
            } else {
                r.fill_alpha(l.x, l.y, l.w, l.h, body);
            }
        }

        if (l.border_w > 0 && l.border.a != 0) {
            Color border = l.border;
            border.a = (uint8_t)(l.alpha == 255 ? l.border.a
                                : (uint32_t)(l.border.a * l.alpha) / 255);
            if (l.radius > 0) {
                r.stroke_round_alpha(l.x, l.y, l.w, l.h, l.radius, border, l.border_w);
            } else {
                r.stroke_alpha(l.x, l.y, l.w, l.h, border, l.border_w);
            }
        }

        if (l.paint) {
            r.s->set_clip(l.x, l.y, l.w, l.h);
            l.paint(r, l.x, l.y, l.w, l.h);
            r.s->reset_clip();
        }

        dirty = dirty.join(Rect{l.x, l.y, l.w, l.h});
    }

    // Завершить кадр: скопировать comp -> out (полностью или по dirty-региону).
    void end() {
        if (!out) return;
        Raster r(*out);
        if (dirty_enabled && !dirty.empty()) {
            r.copy_rect(dirty.x, dirty.y, dirty.w, dirty.h, comp);
        } else {
            r.copy_rect(0, 0, width, height, comp);
        }
        out = nullptr;
    }

    void enable_dirty(bool on) { dirty_enabled = on; }
};

} // namespace x18
