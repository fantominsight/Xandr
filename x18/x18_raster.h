#pragma once
#include "x18_core.h"
#include "x18_surface.h"

namespace x18 {

// ============================================================================
// X18_Raster — софтверный растеризатор.
// Все примитивы рисуют в мировых координатах и обрезаются по clip-региону
// Surface. Только целочисленная математика, никаких аллокаций.
// ============================================================================

// Source-over blend для формата 0xAARRGGBB (dst считается непрозрачным).
inline uint32_t x18_blend_argb(uint32_t dst, uint32_t src) {
    uint32_t a = src >> 24;
    if (a == 0) return dst;
    if (a == 255) return src;
    uint32_t inv = 255 - a;
    uint32_t dr = (dst >> 16) & 255, dg = (dst >> 8) & 255, db = dst & 255;
    uint32_t sr = (src >> 16) & 255, sg = (src >> 8) & 255, sb = src & 255;
    uint32_t r = (sr * a + dr * inv) / 255;
    uint32_t g = (sg * a + dg * inv) / 255;
    uint32_t b = (sb * a + db * inv) / 255;
    return 0xFF000000 | (r << 16) | (g << 8) | b;
}

// Квадрат без переполнения int (для небольших радиусов).
inline bool x18_in_radius(int dx, int dy, int r) {
    return dx * dx + dy * dy <= r * r;
}

struct Raster {
    Surface* s;

    explicit Raster(Surface& surf) : s(&surf) {}

    // --- Вспомогательное: пересечение rect с clip-регионом (мировые коорд.) --
    static bool clip_rect(const Surface& t, int x, int y, int w, int h,
                          int& cx, int& cy, int& cw, int& ch) {
        int ax = x > t.clip_x ? x : t.clip_x;
        int ay = y > t.clip_y ? y : t.clip_y;
        int bx = (x + w) < (t.clip_x + t.clip_w) ? (x + w) : (t.clip_x + t.clip_w);
        int by = (y + h) < (t.clip_y + t.clip_h) ? (y + h) : (t.clip_y + t.clip_h);
        if (bx <= ax || by <= ay) return false;
        cx = ax; cy = ay; cw = bx - ax; ch = by - ay;
        return true;
    }

    // --- Пиксели ----------------------------------------------------------
    void put(int x, int y, Color c) {
        if (x < s->clip_x || x >= s->clip_x + s->clip_w) return;
        if (y < s->clip_y || y >= s->clip_y + s->clip_h) return;
        *s->at(x, y) = c.argb();
    }

    void blend(int x, int y, Color c) {
        if (x < s->clip_x || x >= s->clip_x + s->clip_w) return;
        if (y < s->clip_y || y >= s->clip_y + s->clip_h) return;
        uint32_t* p = s->at(x, y);
        *p = x18_blend_argb(*p, c.argb());
    }

    // --- Прямоугольники ----------------------------------------------------
    void fill(int x, int y, int w, int h, Color c) {
        int cx, cy, cw, ch;
        if (!clip_rect(*s, x, y, w, h, cx, cy, cw, ch)) return;
        uint32_t v = c.argb();
        for (int yy = 0; yy < ch; yy++) {
            uint32_t* row = s->at(cx, cy + yy);
            for (int xx = 0; xx < cw; xx++) row[xx] = v;
        }
    }

    void fill_alpha(int x, int y, int w, int h, Color c) {
        int cx, cy, cw, ch;
        if (!clip_rect(*s, x, y, w, h, cx, cy, cw, ch)) return;
        uint32_t v = c.argb();
        for (int yy = 0; yy < ch; yy++) {
            uint32_t* row = s->at(cx, cy + yy);
            for (int xx = 0; xx < cw; xx++) row[xx] = x18_blend_argb(row[xx], v);
        }
    }

    void stroke(int x, int y, int w, int h, Color c, int t = 1) {
        if (t < 1) t = 1;
        fill(x, y, w, t, c);
        fill(x, y + h - t, w, t, c);
        fill(x, y, t, h, c);
        fill(x + w - t, y, t, h, c);
    }

    void stroke_alpha(int x, int y, int w, int h, Color c, int t = 1) {
        if (t < 1) t = 1;
        fill_alpha(x, y, w, t, c);
        fill_alpha(x, y + h - t, w, t, c);
        fill_alpha(x, y, t, h, c);
        fill_alpha(x + w - t, y, t, h, c);
    }

    // --- Скруглённые прямоугольники ----------------------------------------
    void fill_round(int x, int y, int w, int h, int r, Color c) {
        if (r <= 0 || 2 * r > w || 2 * r > h) { fill(x, y, w, h, c); return; }
        fill(x + r, y, w - 2 * r, h, c);
        fill(x, y + r, r, h - 2 * r, c);
        fill(x + w - r, y + r, r, h - 2 * r, c);
        for (int cy = 0; cy < r; cy++) {
            for (int cx = 0; cx < r; cx++) {
                if (x18_in_radius(cx - r, cy - r, r)) {
                    put(x + cx, y + cy, c);
                    put(x + w - 1 - cx, y + cy, c);
                    put(x + cx, y + h - 1 - cy, c);
                    put(x + w - 1 - cx, y + h - 1 - cy, c);
                }
            }
        }
    }

    void fill_round_alpha(int x, int y, int w, int h, int r, Color c) {
        if (r <= 0 || 2 * r > w || 2 * r > h) { fill_alpha(x, y, w, h, c); return; }
        fill_alpha(x + r, y, w - 2 * r, h, c);
        fill_alpha(x, y + r, r, h - 2 * r, c);
        fill_alpha(x + w - r, y + r, r, h - 2 * r, c);
        for (int cy = 0; cy < r; cy++) {
            for (int cx = 0; cx < r; cx++) {
                if (x18_in_radius(cx - r, cy - r, r)) {
                    blend(x + cx, y + cy, c);
                    blend(x + w - 1 - cx, y + cy, c);
                    blend(x + cx, y + h - 1 - cy, c);
                    blend(x + w - 1 - cx, y + h - 1 - cy, c);
                }
            }
        }
    }

    // Только верхние углы (панели, заголовки).
    void fill_round_top_alpha(int x, int y, int w, int h, int r, Color c) {
        if (r <= 0 || 2 * r > w || r > h) { fill_alpha(x, y, w, h, c); return; }
        fill_alpha(x + r, y, w - 2 * r, h, c);
        fill_alpha(x, y + r, w, h - r, c);
        for (int cy = 0; cy < r; cy++) {
            for (int cx = 0; cx < r; cx++) {
                if (x18_in_radius(cx - r, cy - r, r)) {
                    blend(x + cx, y + cy, c);
                    blend(x + w - 1 - cx, y + cy, c);
                }
            }
        }
    }

    void stroke_round(int x, int y, int w, int h, int r, Color c, int t = 1) {
        if (t < 1) t = 1;
        if (r <= 0 || 2 * r > w || 2 * r > h) { stroke(x, y, w, h, c, t); return; }
        fill(x + r, y, w - 2 * r, t, c);
        fill(x + r, y + h - t, w - 2 * r, t, c);
        fill(x, y + r, t, h - 2 * r, c);
        fill(x + w - t, y + r, t, h - 2 * r, c);
        int r_out = r * r;
        int r_in = (r - t) * (r - t);
        for (int cy = 0; cy < r; cy++) {
            for (int cx = 0; cx < r; cx++) {
                int d2 = (cx - r) * (cx - r) + (cy - r) * (cy - r);
                if (d2 >= r_in && d2 <= r_out) {
                    put(x + cx, y + cy, c);
                    put(x + w - 1 - cx, y + cy, c);
                    put(x + cx, y + h - 1 - cy, c);
                    put(x + w - 1 - cx, y + h - 1 - cy, c);
                }
            }
        }
    }

    void stroke_round_alpha(int x, int y, int w, int h, int r, Color c, int t = 1) {
        if (t < 1) t = 1;
        if (r <= 0 || 2 * r > w || 2 * r > h) { stroke_alpha(x, y, w, h, c, t); return; }
        fill_alpha(x + r, y, w - 2 * r, t, c);
        fill_alpha(x + r, y + h - t, w - 2 * r, t, c);
        fill_alpha(x, y + r, t, h - 2 * r, c);
        fill_alpha(x + w - t, y + r, t, h - 2 * r, c);
        int r_out = r * r;
        int r_in = (r - t) * (r - t);
        for (int cy = 0; cy < r; cy++) {
            for (int cx = 0; cx < r; cx++) {
                int d2 = (cx - r) * (cx - r) + (cy - r) * (cy - r);
                if (d2 >= r_in && d2 <= r_out) {
                    blend(x + cx, y + cy, c);
                    blend(x + w - 1 - cx, y + cy, c);
                    blend(x + cx, y + h - 1 - cy, c);
                    blend(x + w - 1 - cx, y + h - 1 - cy, c);
                }
            }
        }
    }

    // --- Линии (Bresenham + штамп толщины) ---------------------------------
    void line(int x0, int y0, int x1, int y1, Color c, int t = 1) {
        if (t < 1) t = 1;
        int dx = x1 > x0 ? x1 - x0 : x0 - x1;
        int dy = y1 > y0 ? y1 - y0 : y0 - y1;
        int sx = x0 < x1 ? 1 : -1;
        int sy = y0 < y1 ? 1 : -1;
        int err = dx - dy;
        int hw = (t - 1) / 2;
        while (true) {
            if (t <= 1) {
                put(x0, y0, c);
            } else {
                fill(x0 - hw, y0 - hw, t, t, c);
            }
            if (x0 == x1 && y0 == y1) break;
            int e2 = 2 * err;
            if (e2 > -dy) { err -= dy; x0 += sx; }
            if (e2 < dx)  { err += dx; y0 += sy; }
        }
    }

    // --- Эллипсы и круги ---------------------------------------------------
    void fill_ellipse(int cx, int cy, int rx, int ry, Color c) {
        if (rx <= 0 || ry <= 0) return;
        long rxx = (long)rx * rx, ryy = (long)ry * ry, rxy = (long)rx * ry;
        for (int y = -ry; y <= ry; y++) {
            for (int x = -rx; x <= rx; x++) {
                if ((long)x * x * ryy + (long)y * y * rxx <= rxy * rxy) {
                    put(cx + x, cy + y, c);
                }
            }
        }
    }

    void stroke_ellipse(int cx, int cy, int rx, int ry, Color c, int t = 1) {
        if (t < 1) t = 1;
        if (rx <= 0 || ry <= 0) return;
        long rxx = (long)rx * rx, ryy = (long)ry * ry, rxy = (long)rx * ry;
        long rx_in = (long)(rx - t) * (rx - t);
        long ry_in = (long)(ry - t) * (ry - t);
        for (int y = -ry; y <= ry; y++) {
            for (int x = -rx; x <= rx; x++) {
                long d = (long)x * x * ryy + (long)y * y * rxx;
                long inner = rx_in > 0 ? (long)x * x * ry_in + (long)y * y * rx_in : 0;
                if (d <= rxy * rxy && d > inner) {
                    put(cx + x, cy + y, c);
                }
            }
        }
    }

    void fill_circle(int cx, int cy, int r, Color c) {
        fill_ellipse(cx, cy, r, r, c);
    }

    void stroke_circle(int cx, int cy, int r, Color c, int t = 1) {
        stroke_ellipse(cx, cy, r, r, c, t);
    }

    // --- Треугольники и многоугольники -------------------------------------
    void fill_triangle(int x0, int y0, int x1, int y1, int x2, int y2, Color c) {
        int min_x = x0 < x1 ? (x0 < x2 ? x0 : x2) : (x1 < x2 ? x1 : x2);
        int max_x = x0 > x1 ? (x0 > x2 ? x0 : x2) : (x1 > x2 ? x1 : x2);
        int min_y = y0 < y1 ? (y0 < y2 ? y0 : y2) : (y1 < y2 ? y1 : y2);
        int max_y = y0 > y1 ? (y0 > y2 ? y0 : y2) : (y1 > y2 ? y1 : y2);

        int cx, cy, cw, ch;
        if (!clip_rect(*s, min_x, min_y, max_x - min_x + 1, max_y - min_y + 1,
                       cx, cy, cw, ch)) return;

        long area = (long)x0 * (y1 - y2) + (long)x1 * (y2 - y0) + (long)x2 * (y0 - y1);
        if (area == 0) return;
        bool sign = area > 0;

        for (int y = cy; y < cy + ch; y++) {
            for (int x = cx; x < cx + cw; x++) {
                long e0 = (long)(x - x0) * (y1 - y0) - (long)(y - y0) * (x1 - x0);
                long e1 = (long)(x - x1) * (y2 - y1) - (long)(y - y1) * (x2 - x1);
                long e2 = (long)(x - x2) * (y0 - y2) - (long)(y - y2) * (x0 - x2);
                if (((e0 >= 0) == sign) && ((e1 >= 0) == sign) && ((e2 >= 0) == sign)) {
                    *s->at(x, y) = c.argb();
                }
            }
        }
    }

    // Выпуклый многоугольник (веер из первой вершины).
    void fill_poly(const int* xs, const int* ys, int n, Color c) {
        if (n < 3) return;
        for (int i = 1; i < n - 1; i++) {
            fill_triangle(xs[0], ys[0], xs[i], ys[i], xs[i + 1], ys[i + 1], c);
        }
    }

    // --- Градиенты ---------------------------------------------------------
    void gradient_v(int x, int y, int w, int h, Color a, Color b) {
        int cx, cy, cw, ch;
        if (!clip_rect(*s, x, y, w, h, cx, cy, cw, ch)) return;
        int den = h - 1;
        if (den <= 0) den = 1;
        for (int row = 0; row < ch; row++) {
            int gy = cy + row;
            int t = (gy - y) * 256 / den;
            if (t < 0) t = 0; else if (t > 256) t = 256;
            int inv = 256 - t;
            Color c((uint8_t)((a.r * inv + b.r * t) / 256),
                    (uint8_t)((a.g * inv + b.g * t) / 256),
                    (uint8_t)((a.b * inv + b.b * t) / 256));
            fill(cx, gy, cw, 1, c);
        }
    }

    void gradient_h(int x, int y, int w, int h, Color a, Color b) {
        int cx, cy, cw, ch;
        if (!clip_rect(*s, x, y, w, h, cx, cy, cw, ch)) return;
        int den = w - 1;
        if (den <= 0) den = 1;
        for (int row = 0; row < ch; row++) {
            uint32_t* line = s->at(cx, cy + row);
            for (int col = 0; col < cw; col++) {
                int gx = cx + col;
                int t = (gx - x) * 256 / den;
                if (t < 0) t = 0; else if (t > 256) t = 256;
                int inv = 256 - t;
                Color c((uint8_t)((a.r * inv + b.r * t) / 256),
                        (uint8_t)((a.g * inv + b.g * t) / 256),
                        (uint8_t)((a.b * inv + b.b * t) / 256));
                line[col] = c.argb();
            }
        }
    }

    // Радиальный градиент от внутреннего цвета к внешнему.
    void gradient_radial(int cx, int cy, int r, Color inner, Color outer) {
        if (r <= 0) return;
        int r2 = r * r;
        for (int y = cy - r; y <= cy + r; y++) {
            for (int x = cx - r; x <= cx + r; x++) {
                int dx = x - cx, dy = y - cy;
                int d2 = dx * dx + dy * dy;
                if (d2 > r2) continue;
                int t = d2 * 256 / r2;
                int inv = 256 - t;
                Color c((uint8_t)((inner.r * inv + outer.r * t) / 256),
                        (uint8_t)((inner.g * inv + outer.g * t) / 256),
                        (uint8_t)((inner.b * inv + outer.b * t) / 256));
                put(x, y, c);
            }
        }
    }

    // --- Блиты изображений -------------------------------------------------
    void blit(int dx, int dy, const Surface& src) {
        int ax = dx > s->clip_x ? dx : s->clip_x;
        int ay = dy > s->clip_y ? dy : s->clip_y;
        int bx = (dx + src.w) < (s->clip_x + s->clip_w) ? (dx + src.w) : (s->clip_x + s->clip_w);
        int by = (dy + src.h) < (s->clip_y + s->clip_h) ? (dy + src.h) : (s->clip_y + s->clip_h);
        if (bx <= ax || by <= ay) return;
        for (int yy = ay; yy < by; yy++) {
            uint32_t* dp = s->at(ax, yy);
            const uint32_t* sp = src.pixels + (yy - dy) * src.pitch + (ax - dx);
            for (int xx = ax; xx < bx; xx++) {
                uint32_t px = *sp++;
                uint32_t a = px >> 24;
                if (a == 255) *dp = px;
                else if (a != 0) *dp = x18_blend_argb(*dp, px);
                dp++;
            }
        }
    }

    // Масштабированный блит: nearest или билинейная интерполяция (16.16).
    void blit_scaled(int dx, int dy, int dw, int dh, const Surface& src, bool smooth = true) {
        if (dw <= 0 || dh <= 0 || src.w <= 0 || src.h <= 0) return;
        int cx, cy, cw, ch;
        if (!clip_rect(*s, dx, dy, dw, dh, cx, cy, cw, ch)) return;
        long sx_step = ((long)src.w << 16) / dw;
        long sy_step = ((long)src.h << 16) / dh;
        for (int row = 0; row < ch; row++) {
            int gy = cy + row;
            long sy = ((long)(gy - dy) << 16) + (sx_step >> 1);
            uint32_t* line = s->at(cx, gy);
            for (int col = 0; col < cw; col++) {
                long sx = ((long)(cx + col - dx) << 16) + (sy_step >> 1);
                uint32_t px;
                if (smooth) {
                    int x0 = (int)(sx >> 16), y0 = (int)(sy >> 16);
                    if (x0 < 0) x0 = 0; else if (x0 >= src.w - 1) x0 = src.w - 1;
                    if (y0 < 0) y0 = 0; else if (y0 >= src.h - 1) y0 = src.h - 1;
                    int fx = (int)(sx & 0xFFFF), fy = (int)(sy & 0xFFFF);
                    const uint32_t* p00 = src.pixels + (long)y0 * src.pitch + x0;
                    const uint32_t* p10 = p00 + 1;
                    const uint32_t* p01 = p00 + src.pitch;
                    const uint32_t* p11 = p01 + 1;
                    uint32_t c00 = *p00, c10 = *p10, c01 = *p01, c11 = *p11;
                    int ix = 0x10000 - fx, iy = 0x10000 - fy;
                    int r = (((c00 >> 16 & 255) * ix + (c10 >> 16 & 255) * fx) >> 16);
                    int g = (((c00 >> 8 & 255) * ix + (c10 >> 8 & 255) * fx) >> 16);
                    int b = (((c00 & 255) * ix + (c10 & 255) * fx) >> 16);
                    int r2 = (((c01 >> 16 & 255) * ix + (c11 >> 16 & 255) * fx) >> 16);
                    int g2 = (((c01 >> 8 & 255) * ix + (c11 >> 8 & 255) * fx) >> 16);
                    int b2 = (((c01 & 255) * ix + (c11 & 255) * fx) >> 16);
                    px = 0xFF000000 | (((r * iy + r2 * fy) >> 16) << 16) |
                         (((g * iy + g2 * fy) >> 16) << 8) | ((b * iy + b2 * fy) >> 16);
                } else {
                    int x0 = (int)(sx >> 16), y0 = (int)(sy >> 16);
                    if (x0 < 0) x0 = 0; else if (x0 >= src.w) x0 = src.w - 1;
                    if (y0 < 0) y0 = 0; else if (y0 >= src.h) y0 = src.h - 1;
                    px = src.pixels[(long)y0 * src.pitch + x0];
                }
                line[col] = px;
            }
        }
    }

    // Копия региона между поверхностями одной системы координат.
    void copy_rect(int x, int y, int w, int h, const Surface& src) {
        int cx, cy, cw, ch;
        if (!clip_rect(*s, x, y, w, h, cx, cy, cw, ch)) return;
        for (int row = 0; row < ch; row++) {
            uint32_t* dp = s->at(cx, cy + row);
            const uint32_t* sp = src.at(cx, cy + row);
            for (int col = 0; col < cw; col++) dp[col] = sp[col];
        }
    }

    // --- Кривые ------------------------------------------------------------
    void quad_bezier(int x0, int y0, int x1, int y1, int x2, int y2,
                     Color c, int steps = 16) {
        if (steps < 1) steps = 1;
        int px = x0, py = y0;
        for (int i = 1; i <= steps; i++) {
            long t = ((long)i << 16) / steps;    // 16.16
            long it = 65536 - t;
            long w0 = (it * it) >> 16;
            long w1 = (2 * t * it) >> 16;
            long w2 = (t * t) >> 16;
            int nx = (int)(((long)x0 * w0 + (long)x1 * w1 + (long)x2 * w2) >> 16);
            int ny = (int)(((long)y0 * w0 + (long)y1 * w1 + (long)y2 * w2) >> 16);
            line(px, py, nx, ny, c);
            px = nx; py = ny;
        }
    }

    // --- Анализ ------------------------------------------------------------
    // Средний цвет региона (используется для ASCII-превью и самопроверок).
    uint32_t sample_avg(int x, int y, int w, int h) {
        int cx, cy, cw, ch;
        if (!clip_rect(*s, x, y, w, h, cx, cy, cw, ch)) return 0;
        long sr = 0, sg = 0, sb = 0;
        for (int row = 0; row < ch; row++) {
            uint32_t* line = s->at(cx, cy + row);
            for (int col = 0; col < cw; col++) {
                uint32_t p = line[col];
                sr += (p >> 16) & 255;
                sg += (p >> 8) & 255;
                sb += p & 255;
            }
        }
        int n = cw * ch;
        if (n <= 0) return 0xFF000000;
        return 0xFF000000 | ((uint32_t)(sr / n) << 16) |
               ((uint32_t)(sg / n) << 8) | (uint32_t)(sb / n);
    }
};

} // namespace x18
