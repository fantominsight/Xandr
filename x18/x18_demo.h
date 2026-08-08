#pragma once
#include "x18_raster.h"
#include "x18_font.h"

namespace x18 {

// ============================================================================
// Демо-сцена X18: «рабочий стол» в стиле Foxiwium — фон-градиент, несколько
// полупрозрачных окон со скруглениями, нижняя панель и меню. Одна и та же
// функция используется на хосте (полный кадр 640x400) и внутри ОС (по плиткам
// 8x8): все примитивы обрезаются по clip-региону Surface, поэтому сцена
// корректно рисуется на любой плитке.
// ============================================================================

// Панель задач, окна и прочие сцены используют эти акценты.
namespace demo {
    constexpr Color BG_TOP      {24, 24, 44};
    constexpr Color BG_BOTTOM   {46, 42, 74};
    constexpr Color GLASS_WIN   {34, 36, 52, 208};
    constexpr Color GLASS_TITLE {42, 44, 62, 232};
    constexpr Color GLASS_PANEL {36, 38, 48, 216};
    constexpr Color GLASS_MENU  {30, 32, 44, 236};
    constexpr Color EDGE        {255, 255, 255, 26};
    constexpr Color ACCENT      {139, 92, 246};
    constexpr Color GREEN       {52, 199, 89};
    constexpr Color ORANGE      {246, 116, 0};
    constexpr Color RED         {237, 21, 21};
    constexpr Color TERM_BG     {13, 13, 20};
}

// Контент окна "Files": сетка папок.
inline void paint_files(Raster& r, int x, int y, int w, int h) {
    r.fill(x, y, w, h, demo::GLASS_WIN);
    int fx = x + 10, fy = y + 10;
    for (int i = 0; i < 6; i++) {
        int ix = fx + (i % 3) * 80;
        int iy = fy + (i / 3) * 70;
        if (iy + 50 > y + h - 6) break;
        r.fill_round(ix, iy, 56, 34, 4, demo::ACCENT);          // папка
        r.fill_round(ix, iy, 22, 8, 3, Color(167, 139, 250));   // "язычок"
    }
}

// Контент окна "Terminal": тёмный фон с текстом (если text) или полосами.
inline void paint_term(Raster& r, int x, int y, int w, int h, bool text) {
    r.fill(x, y, w, h, demo::TERM_BG);
    if (text) {
        static const char* lines[] = {
            "foxiwium@x18:~$ make",
            "[done] SINGLE BOOTABLE ISO",
            "foxiwium@x18:~$ ./x18",
            "X18 session ready.",
            "CPU: software renderer",
        };
        for (int i = 0; i < 5; i++) {
            if (i * 16 + 8 >= h - 8) break;
            draw_text(r, x + 8, y + 6 + i * 16, lines[i],
                      lines[i][0] == 'f' ? palette::Green : palette::Text);
        }
    } else {
        for (int i = 0; i < 3; i++) {
            if (i * 18 + 10 >= h - 8) break;
            r.fill_round(x + 10, y + 8 + i * 18, 8, 8, 2,
                         i == 0 ? demo::GREEN : palette::TextDim);
        }
    }
    r.fill(x, y + h - 20, w, 1, demo::EDGE);
    if (text) {
        draw_text(r, x + 8, y + h - 16, "fox$", demo::ACCENT);
        r.fill(x + 8 + 5 * 8, y + h - 16, 8, 14, demo::ACCENT);   // курсор
    }
}

// Контент окна "Monitor": полоски загрузки CPU/RAM.
inline void paint_mon(Raster& r, int x, int y, int w, int h, bool text) {
    r.fill(x, y, w, h, demo::GLASS_WIN);
    if (text) {
        draw_text(r, x + 10, y + 8, "System Monitor", palette::Text);
        draw_text(r, x + 10, y + 26, "CPU", palette::TextDim);
    }
    r.fill_round(x + 10, y + 38, w - 20, 8, 4, Color(20, 20, 30));
    r.fill_round(x + 10, y + 38, (w - 20) * 3 / 5, 8, 4, demo::ACCENT);
    if (text) {
        draw_text(r, x + 10, y + 54, "Memory", palette::TextDim);
    }
    r.fill_round(x + 10, y + 66, w - 20, 8, 4, Color(20, 20, 30));
    r.fill_round(x + 10, y + 66, (w - 20) * 2 / 5, 8, 4, demo::GREEN);
}

// Одно окно со скруглённым стеклянным телом, заголовком и кнопками.
inline void demo_window(Raster& r, int x, int y, int w, int h,
                        Color accent, const char* title, bool text) {
    const int R = 14, TH = 28;

    // Тело окна (полупрозрачное).
    r.fill_round_alpha(x, y, w, h, R, demo::GLASS_WIN);
    // Заголовок (только верхние углы).
    r.fill_round_top_alpha(x, y, w, TH, R, demo::GLASS_TITLE);
    // Тонкая рамка.
    r.stroke_round_alpha(x, y, w, h, R, demo::EDGE, 1);
    // Блик под заголовком.
    r.fill_alpha(x + R, y + TH, w - 2 * R, 1, Color(255, 255, 255, 30));

    // Кнопки окна справа (Breeze-стиль).
    int by = y + 6, bs = 16, gap = 4;
    r.fill_round_alpha(x + w - bs - 8,  by, bs, bs, 5, demo::RED);     // close
    r.fill_round_alpha(x + w - 2 * bs - gap - 8, by, bs, bs, 5, demo::GREEN);   // max
    r.fill_round_alpha(x + w - 3 * bs - 2 * gap - 8, by, bs, bs, 5, demo::ORANGE); // min

    // Подсветка активного заголовка.
    r.fill(x + R, y + TH - 2, w - 2 * R, 2, accent);

    if (text && title) {
        draw_text(r, x + 12, y + 8, title, palette::Text);
    } else {
        // Без шрифта — просто цветной квадратик-логотип.
        r.fill_round(x + 12, y + 7, 14, 14, 4, accent);
    }
}

// Полная сцена рабочего стола. При text=false шрифт не используется
// (нужно для маленького бинарника внутри ОС).
inline void demo_scene(Raster& r, int W, int H, int frame, bool text) {
    (void)frame;

    // --- Фон ---------------------------------------------------------------
    r.gradient_v(0, 0, W, H, demo::BG_TOP, demo::BG_BOTTOM);

    // Мягкие акцентные пятна (полупрозрачные круги).
    r.fill_ellipse(W - 150, 60, 90, 70, Color(139, 92, 246, 60));
    r.fill_ellipse(80, H - 160, 100, 80, Color(52, 199, 89, 40));
    r.fill_ellipse(W / 2, H / 2 - 60, 120, 70, Color(97, 175, 239, 30));

    // --- Окна --------------------------------------------------------------
    demo_window(r, 30,  30,  300, 220, demo::ACCENT, "Files", text);
    paint_files(r, 30, 30 + 28, 300, 220 - 28);

    demo_window(r, 350, 90, 300, 200, demo::GREEN, "Terminal", text);
    paint_term(r, 350, 90 + 28, 300, 200 - 28, text);

    demo_window(r, 120, 190, 280, 170, demo::ACCENT, "System Monitor", text);
    paint_mon(r, 120, 190 + 28, 280, 170 - 28, text);

    // --- Нижняя панель (стекло, только верхние углы) -----------------------
    int ph = 44;
    int py = H - ph;
    r.fill_round_top_alpha(0, py, W, ph, 14, demo::GLASS_PANEL);
    r.fill_alpha(0, py, W, 1, Color(255, 255, 255, 26));   // блик сверху

    // Кнопка-«пуск»: ромб.
    int lcx = 26, lcy = py + ph / 2, hs = 9;
    Color logo = demo::ACCENT;
    r.line(lcx, lcy - hs, lcx + hs, lcy, logo, 2);
    r.line(lcx + hs, lcy, lcx, lcy + hs, logo, 2);
    r.line(lcx, lcy + hs, lcx - hs, lcy, logo, 2);
    r.line(lcx - hs, lcy, lcx, lcy - hs, logo, 2);

    // Задачи-«пилюли».
    int tx = 64;
    const char* tasks[] = {"Files", "Terminal", "Monitor"};
    for (int i = 0; i < 3; i++) {
        int tw = 84;
        Color pill = (i == 0) ? Color(139, 92, 246, 110) : Color(255, 255, 255, 16);
        r.fill_round_alpha(tx, py + 6, tw, ph - 12, 9, pill);
        if (i == 0) r.fill(tx + 4, py + ph - 4, tw - 8, 2, demo::ACCENT);
        if (text) {
            draw_text(r, tx + 10, py + 14, tasks[i], palette::Text);
        } else {
            r.fill_round(tx + 12, py + 14, 12, 12, 3, (i == 0) ? demo::ACCENT
                           : (i == 1) ? demo::GREEN : demo::ORANGE);
        }
        tx += tw + 6;
    }

    // Часы справа.
    if (text) {
        char clock[6] = {(char)('0' + (frame / 60 / 10) % 3),
                         (char)('0' + (frame / 60) % 10),
                         ':', (char)('0' + (frame % 60) / 10),
                         (char)('0' + (frame % 60) % 10), 0};
        draw_text(r, W - 52, py + 14, clock, palette::Text);
    } else {
        r.fill_circle(W - 34, py + ph / 2, 4, demo::ACCENT);
    }

    // --- Всплывающее меню (слева снизу, как Kickoff) ----------------------
    int mx = 6, my = py - 92, mw = 130, mh = 88;
    r.fill_round_alpha(mx, my, mw, mh, 12, demo::GLASS_MENU);
    r.stroke_round_alpha(mx, my, mw, mh, 12, demo::EDGE, 1);
    r.fill_round_alpha(mx + 6, my + 8, mw - 12, 22, 7, Color(139, 92, 246, 190));
    if (text) {
        draw_text(r, mx + 14, my + 13, "Configure", palette::Text);
        draw_text(r, mx + 14, my + 38, "Open Terminal", palette::Text);
        draw_text(r, mx + 14, my + 62, "Leave", palette::TextDim);
    } else {
        r.fill_round(mx + 12, my + 11, 10, 10, 3, palette::Text);
        r.fill_round(mx + 12, my + 40, 10, 10, 3, palette::Text);
    }

    // --- Демонстрация кривой и эллипса (проверка примитивов) ---------------
    r.stroke_ellipse(W - 70, H - 110, 24, 16, Color(229, 192, 123, 120), 2);
    r.quad_bezier(10, H - 60, W / 2, H - 120, W - 10, H - 60,
                  Color(229, 192, 123, 160), 24);
}

} // namespace x18
