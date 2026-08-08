# Xandr

Лёгкий софтверный рендерер для Linux-дистрибутива Foxiwium. Тип сессии — **X18**.

Без GPU, без зависимостей: целочисленная математика, только пиксельные буферы.
Запускается и как обычный Linux-бинарник (host-демо), и как плоский бинарь
процесса внутри Foxiwium.

![X18 рабочая оболочка](https://i.ibb.co/JR7Qm9rC/Screenshot-from-2026-08-08-05-23-16.png)

## Возможности

- софтверный растеризатор: линии, прямоугольники, закругления, заливка,
  градиенты, кривые Безье, альфа-смешивание;
- композитор сессии X18: слои + dirty-rect перерисовка;
- встроенный 8x16 шрифт (как в ядре Foxiwium);
- ASCII-превью (рендер плитками 8x8) — тот же путь, что использует бинарь в ОС;
- freestanding-сборка для ядра: `-mno-sse -mno-sse2 -mno-mmx`, без libc.

## Структура

```
x18/            движок (header-only): core, surface, raster, font, session, demo
os/             вход в ОС: os_main.cpp (_start), link.ld (org 0x400000)
host/           host-демо для Linux (чистый stdio)
tools/          gen_font.py — генерация x18_font.h из шрифта ядра
```

## Сборка

```sh
make            # всё
make host       # host-демо: build/x18_host (Linux ELF)
make os         # build/x18.bin — плоский бинарь для Foxiwium (org 0x400000)
make check      # отрендерить BMP + ASCII-превью, показать чексуммы
make embed      # сгенерировать build/x18_bin.h для встраивания в ядро
make font       # пересоздать x18/x18_font.h из шрифта ядра
make clean
```

### Host

```sh
make host
./build/x18_host --out frame.bmp --w 640 --h 400
./build/x18_host --ascii --w 320 --h 200
```

### В Foxiwium

`os_main.cpp` рендерит демо-сцену и выводит кадр в debug-порт ядра
(syscall `write` -> порт `0xE9`), затем завершает процесс (syscall `exit`).
Лимит размера бинаря — 64 КБ (загрузчик ядра маппит страницы с `0x400000`).

Интеграция с бэк-буфером ядра без изменения кода ОС — см. `x18/x18_os.h`
(поверх `framebuffer::back` через `x18_foxiwium_surface()`).
