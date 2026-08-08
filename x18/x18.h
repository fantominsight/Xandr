#pragma once

// ============================================================================
// Xandr — лёгкий софтверный рендерер для Foxiwium.
// Единая точка входа: #include "x18/x18.h"
//
//   x18::Color, x18::Rect           — базовые типы
//   x18::Surface                    — пиксельный буфер 0xAARRGGBB
//   x18::Raster                     — софтверный растеризатор (примитивы)
//   x18::Session                    — композитор сессии X18 (слои + dirty)
//   x18::draw_text / font_data      — встроенный 8x16 шрифт (как в ядре)
//   x18::demo_scene()               — демо-сцена «рабочий стол»
//   x18::SESSION_X18                — тип сессии (0x18)
// ============================================================================

#include "x18_core.h"
#include "x18_surface.h"
#include "x18_raster.h"
#include "x18_font.h"
#include "x18_session.h"
#include "x18_demo.h"
