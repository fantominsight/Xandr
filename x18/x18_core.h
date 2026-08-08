#pragma once
#include <stdint.h>
#include <stddef.h>

// ============================================================================
// Xandr — лёгкий софтверный рендерер для Foxiwium.
// Сессия X18: компоновка кадра целиком на CPU, без GPU и без тяжёлой графики,
// чтобы работать даже на старых видеокартах (любой VBE/EFI framebuffer).
//
// Этот модуль самодостаточен: чистый C++, целочисленная математика, без
// зависимостей, без аллокаций, без SSE/FPU. Его можно собирать и как обычный
// host-бинарник (тесты, BMP), и как плоский бинарь внутри Foxiwium, и как
// часть самого ядра (см. x18_os.h).
// ============================================================================

namespace x18 {

// Тип сессии этого движка.
constexpr uint32_t SESSION_X18 = 0x18;

// Значение по умолчанию (режим "старых видеокарт", 640x400).
constexpr int X18_DEF_WIDTH  = 640;
constexpr int X18_DEF_HEIGHT = 400;

// Формат пикселя: 0xAARRGGBB (как в ядре Foxiwium).
struct Color {
    uint8_t r, g, b, a;

    constexpr Color() : r(0), g(0), b(0), a(255) {}
    constexpr Color(uint8_t r_, uint8_t g_, uint8_t b_, uint8_t a_ = 255)
        : r(r_), g(g_), b(b_), a(a_) {}

    constexpr static Color rgb(uint8_t r_, uint8_t g_, uint8_t b_) {
        return Color(r_, g_, b_);
    }

    constexpr uint32_t argb() const {
        return (uint32_t(a) << 24) | (uint32_t(r) << 16) |
               (uint32_t(g) << 8) | uint32_t(b);
    }

    constexpr static Color from_argb(uint32_t v) {
        return Color(uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v),
                     uint8_t(v >> 24));
    }
};

struct Point { int x, y; };

struct Size { int w, h; };

struct Rect {
    int x, y, w, h;

    int x1() const { return x + w; }
    int y1() const { return y + h; }

    bool empty() const { return w <= 0 || h <= 0; }

    bool contains(int px, int py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }

    Rect intersect(const Rect& o) const {
        int ax = x > o.x ? x : o.x;
        int ay = y > o.y ? y : o.y;
        int bx = x1() < o.x1() ? x1() : o.x1();
        int by = y1() < o.y1() ? y1() : o.y1();
        if (bx <= ax || by <= ay) return Rect{0, 0, 0, 0};
        return Rect{ax, ay, bx - ax, by - ay};
    }

    Rect join(const Rect& o) const {
        int ax = x < o.x ? x : o.x;
        int ay = y < o.y ? y : o.y;
        int bx = x1() > o.x1() ? x1() : o.x1();
        int by = y1() > o.y1() ? y1() : o.y1();
        return Rect{ax, ay, bx - ax, by - ay};
    }

    void expand_to(int px, int py) {
        int ax = x, ay = y, bx = x + w, by = y + h;
        if (px < ax) ax = px;
        if (px >= bx) bx = px + 1;
        if (py < ay) ay = py;
        if (py >= by) by = py + 1;
        x = ax; y = ay; w = bx - ax; h = by - ay;
    }
};

// Тема по умолчанию (палитра Foxiwium, тёмная, как в ядре).
namespace palette {
    constexpr Color Background  {26, 26, 46};
    constexpr Color Panel       {40, 42, 58};
    constexpr Color Accent      {139, 92, 246};
    constexpr Color AccentSoft  {167, 139, 250};
    constexpr Color Text        {240, 240, 240};
    constexpr Color TextDim     {140, 140, 160};
    constexpr Color WindowBg    {30, 30, 50};
    constexpr Color WindowTitle {139, 92, 246};
    constexpr Color Border      {60, 60, 80};
    constexpr Color Button      {50, 52, 70};
    constexpr Color Taskbar     {20, 20, 36};
    constexpr Color Red         {220, 50, 47};
    constexpr Color Green       {152, 195, 121};
    constexpr Color Blue        {97, 175, 239};
    constexpr Color Yellow      {229, 192, 123};
}

} // namespace x18
