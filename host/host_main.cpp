// Xandr — host-демо (чистый Linux, без зависимостей).
// Рендерит сессию X18 через движок и сохраняет кадр в 24-битный BMP.
// Использование: ./build/x18_host [--out out.bmp] [--w 640] [--h 400]
//                [--frames 1] [--no-text] [--check]

#include "../x18/x18.h"
#include "../x18/x18_ascii.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace x18;

static uint32_t* g_comp = nullptr;
static uint32_t* g_out = nullptr;

static int g_W = X18_DEF_WIDTH;
static int g_H = X18_DEF_HEIGHT;
static int g_frame = 0;
static bool g_text = true;

static void emit_stdout(const void* buf, int len, void*) {
    fwrite(buf, 1, (size_t)len, stdout);
}

// Сцена как слой композитора (без захвата -> совместимо с C-функцией).
static void paint_scene(Raster& r, int, int, int, int) {
    demo_scene(r, g_W, g_H, g_frame, g_text);
}

// 24-битный BMP (BGR, снизу вверх, строки дополнены до 4 байт).
static bool write_bmp(const char* path, const uint32_t* buf, int w, int h) {
    FILE* f = fopen(path, "wb");
    if (!f) return false;

    int row_bytes = w * 3;
    int pad = (4 - (row_bytes % 4)) % 4;
    int data_size = (row_bytes + pad) * h;
    int file_size = 14 + 40 + data_size;

    uint8_t hdr[54] = {0};
    hdr[0] = 'B'; hdr[1] = 'M';
    hdr[2] = (uint8_t)file_size; hdr[3] = (uint8_t)(file_size >> 8);
    hdr[4] = (uint8_t)(file_size >> 16); hdr[5] = (uint8_t)(file_size >> 24);
    hdr[10] = 54;
    hdr[14] = 40;                       // BITMAPINFOHEADER
    hdr[18] = (uint8_t)w; hdr[19] = (uint8_t)(w >> 8);
    hdr[20] = (uint8_t)(w >> 16); hdr[21] = (uint8_t)(w >> 24);
    hdr[22] = (uint8_t)h; hdr[23] = (uint8_t)(h >> 8);
    hdr[24] = (uint8_t)(h >> 16); hdr[25] = (uint8_t)(h >> 24);
    hdr[26] = 1;                        // planes
    hdr[28] = 24;                       // bpp
    if (fwrite(hdr, 1, 54, f) != 54) { fclose(f); return false; }

    uint8_t* rowbuf = new uint8_t[row_bytes + pad];
    for (int y = h - 1; y >= 0; y--) {
        const uint32_t* src = buf + y * w;
        for (int x = 0; x < w; x++) {
            uint32_t p = src[x];
            rowbuf[x * 3 + 0] = (uint8_t)(p & 255);
            rowbuf[x * 3 + 1] = (uint8_t)((p >> 8) & 255);
            rowbuf[x * 3 + 2] = (uint8_t)((p >> 16) & 255);
        }
        for (int i = 0; i < pad; i++) rowbuf[row_bytes + i] = 0;
        if (fwrite(rowbuf, 1, row_bytes + pad, f) != (size_t)(row_bytes + pad)) {
            delete[] rowbuf; fclose(f); return false;
        }
    }
    delete[] rowbuf;
    fclose(f);
    return true;
}

int main(int argc, char** argv) {
    int W = X18_DEF_WIDTH;
    int H = X18_DEF_HEIGHT;
    int frames = 1;
    bool text = true;
    bool ascii = false;
    const char* out_path = "x18_demo.bmp";

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--out") && i + 1 < argc) out_path = argv[++i];
        else if (!strcmp(argv[i], "--w") && i + 1 < argc) W = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--h") && i + 1 < argc) H = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--no-text")) text = false;
        else if (!strcmp(argv[i], "--ascii")) ascii = true;
        else if (!strcmp(argv[i], "--check")) { /* печатаем чексумму */ }
        else {
            fprintf(stderr, "unknown option: %s\n", argv[i]);
            return 1;
        }
    }

    if (W <= 0 || H <= 0 || W > 2048 || H > 2048) {
        fprintf(stderr, "bad size: %dx%d\n", W, H);
        return 1;
    }

    g_W = W; g_H = H; g_text = text;

    // Тот же потоковый путь, что использует бинарь внутри ОС.
    if (ascii) {
        printf("Xandr ascii preview %dx%d (same path as OS binary):\n", W, H);
        uint32_t sum = ascii_preview(W, H, false, emit_stdout, nullptr);
        printf("ascii checksum: 0x%08X\n", sum);
        printf("X18 OK\n");
        return 0;
    }

    g_comp = new uint32_t[(size_t)W * H];
    g_out = new uint32_t[(size_t)W * H];

    Surface comp = Surface::wrap(g_comp, W, H, W);
    Surface out = Surface::wrap(g_out, W, H, W);

    printf("Xandr renderer | session type 0x%02X (X18)\n", SESSION_X18);
    printf("size: %dx%d | software renderer, no GPU, integer math\n", W, H);
    printf("features: alpha, rounded, gradient, bezier, tiles, dirty-rect\n");

    Session sess;
    sess.init(comp.pixels, W, H, W);
    sess.enable_dirty(true);

    uint32_t checksum = 0;
    for (int frame = 0; frame < frames; frame++) {
        g_frame = frame;

        Layer scene;
        scene.x = 0; scene.y = 0; scene.w = W; scene.h = H;
        scene.radius = 0; scene.border_w = 0; scene.alpha = 0;
        scene.body = demo::BG_TOP;
        scene.border = Color(0, 0, 0, 0);
        scene.paint = paint_scene;

        out.clear(0xFF000000);
        sess.frame_begin(out, demo::BG_TOP);
        sess.layer(scene);
        sess.end();

        checksum = 0;
        for (int i = 0; i < W * H; i++) checksum = checksum * 31 + g_out[i];
    }

    if (!write_bmp(out_path, g_out, W, H)) {
        fprintf(stderr, "failed to write %s\n", out_path);
        return 1;
    }

    printf("frame checksum: 0x%08X\n", checksum);
    printf("saved: %s (%dx%d, %u bytes)\n", out_path, W, H,
           (unsigned)(54 + W * 3 * H));

    // Средние цвета нескольких регионов (самопроверка движка).
    Raster r(out);
    uint32_t a = r.sample_avg(0, 0, 40, 30);            // фон сверху
    uint32_t b = r.sample_avg(W - 60, H - 60, 40, 30);  // панель снизу
    printf("sample bg-top: 0x%08X | sample panel: 0x%08X\n", a, b);
    printf("X18 OK\n");

    delete[] g_comp;
    delete[] g_out;
    return 0;
}
