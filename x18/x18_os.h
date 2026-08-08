#pragma once

// ============================================================================
// Xandr <-> Foxiwium kernel glue.
//
// Опциональный мост: если положить папку x18/ в дерево ядра Foxiwium и
// включить этот заголовок (с определённым FOXIWIUM_KERNEL), движок Xandr
// получит Surface прямо над бэк-буфером ядра (framebuffer::back). Тогда
// сессию X18 можно рисовать поверх существующего десктопа, не меняя код ОС —
// достаточно одного вызова из kernel/main.cpp:
//
//   #include "x18/x18_os.h"
//   ...
//   Surface scr = x18::x18_foxiwium_surface();
//   Raster r(scr);
//   x18::demo_scene(r, scr.w, scr.h, 0, true);
//   framebuffer::flip();
//
// Здесь приведён только интерфейс; сборка ведётся стандартным Makefile ядра.
// ============================================================================

#if defined(FOXIWIUM_KERNEL)
#include "graphics/framebuffer.h"
#include "x18_surface.h"

namespace x18 {

// Surface поверх текущего бэк-буфера ядра (0xAARRGGBB, как у ядра).
inline Surface x18_foxiwium_surface() {
    return Surface::wrap(framebuffer::get_buffer(),
                         (int)framebuffer::get_width(),
                         (int)framebuffer::get_height(),
                         (int)(framebuffer::get_pitch() / 4));
}

} // namespace x18
#endif // FOXIWIUM_KERNEL
