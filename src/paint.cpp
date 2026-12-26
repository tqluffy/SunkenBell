#include "paint.hpp"
#include <windows.h>
#include <cmath>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace tide {
const Palette& palette(Zone zone) {
    static constexpr Palette shades[] = {
        {0x050912, 0x102132, 0x315666, 0x347574, 0x82b6a6, 0x20495d, 0x11283e, 0x091628, 0x0b1f30, 0xffa64b},
        {0x030e13, 0x0d2529, 0x22574b, 0x448452, 0xa7c877, 0x1d574e, 0x0a3439, 0x061c25, 0x0b292e, 0xe5f37c},
        {0x100a14, 0x271a27, 0x5c3540, 0x985044, 0xe69861, 0x763832, 0x41202c, 0x1c111f, 0x23131f, 0xff8b36},
        {0x070919, 0x191d34, 0x423764, 0x625184, 0xb29cc7, 0x483c6a, 0x252650, 0x10112b, 0x171331, 0xf47d90},
        {0x050b18, 0x161f32, 0x424654, 0x807053, 0xcdab70, 0x415266, 0x232e46, 0x121326, 0x15192a, 0xffc666},
        {0x080f1a, 0x1e2731, 0x624b45, 0x8f6545, 0xdba96d, 0x914b4c, 0x62415a, 0x222439, 0x34203b, 0xffba72},
        {0x090b15, 0x171e29, 0x434c52, 0x758074, 0xddd2a4, 0x635d5d, 0x363642, 0x131622, 0x1b222d, 0xf08052}};
    return shades[int(zone)];
}
void Canvas::rect(int x, int y, int width, int height, Ink c) {
    int x0 = std::max(0, x), x1 = std::min(W, x + width);
    if (x0 >= x1)
        return;
    int y1 = std::min(H, y + height);
    for (int j = std::max(0, y); j < y1; j++)
        std::fill(row(j) + x0, row(j) + x1, c);
}
void Canvas::wash(int x, int y, int width, int height, Ink c, int alpha) {
    if (alpha >= 255) {
        rect(x, y, width, height, c);
        return;
    }
    if (alpha <= 0)
        return;
    for (int j = std::max(0, y); j < std::min(y + height, H); j++) {
        auto* p = row(j);
        for (int i = std::max(0, x); i < std::min(x + width, W); i++)
            p[i] = tint(p[i], c, alpha);
    }
}
void Canvas::box(int x, int y, int width, int height, Ink c) {
    h(x, y, width, c);
    h(x, y + height - 1, width, c);
    v(x, y, height, c);
    v(x + width - 1, y, height, c);
}
void Canvas::line(int x, int y, int u, int z, Ink c, int alpha) {
    int dx = std::abs(u - x), sx = x < u ? 1 : -1, dy = -std::abs(z - y), sy = y < z ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        dot(x, y, c, alpha);
        if (x == u && y == z)
            break;
        int e = 2 * error;
        if (e >= dy) {
            error += dy;
            x += sx;
        }
        if (e <= dx) {
            error += dx;
            y += sy;
        }
    }
}
void Canvas::oval(int x, int y, int rx, int ry, Ink c, int a) {
    if (rx < 0 || ry < 0)
        return;
    if (!ry) {
        wash(x - rx, y, 2 * rx + 1, 1, c, a);
        return;
    }
    for (int i = -ry; i <= ry; i++) {
        int width = ir(rx * std::sqrt(std::max(0.f, 1.f - sq(i / float(ry)))));
        wash(x - width, y + i, width * 2 + 1, 1, c, a);
    }
}
void Canvas::ring(int x, int y, int rx, int ry, Ink c, int a) {
    if (rx <= 0 || ry <= 0)
        return;
    for (int i = -ry; i <= ry; i++) {
        int j = ir(rx * std::sqrt(std::max(0.f, 1.f - sq(i / float(ry)))));
        dot(x + j, y + i, c, a);
        dot(x - j, y + i, c, a);
    }
    for (int i = -rx; i <= rx; i++) {
        int j = ir(ry * std::sqrt(std::max(0.f, 1.f - sq(i / float(rx)))));
        dot(x + i, y + j, c, a);
        dot(x + i, y - j, c, a);
    }
}
void Canvas::curve(int x, int y, int cx, int cy, int u, int z, Ink c, int a, int width) {
    int steps = clampi((std::abs(cx - x) + std::abs(cy - y) + std::abs(u - cx) + std::abs(z - cy)) / 4, 6, 88);
    int lx = x, ly = y;
    for (int i = 1; i <= steps; i++) {
        float t = i / float(steps), s = 1 - t;
        int px = ir(x * s * s + 2 * t * s * cx + t * t * u), py = ir(y * s * s + 2 * t * s * cy + t * t * z);
        for (int j = 0; j < width; j++)
            line(lx + j, ly, px + j, py, c, a);
        lx = px;
        ly = py;
    }
}
void Canvas::chain(int x, int y, int u, int z, int size, Ink c, Ink edge) {
    float len = std::sqrt(float((u - x) * (u - x) + (z - y) * (z - y)));
    int steps = std::max(1, ir(len / float(size * 2 + 2)));
    for (int i = 0; i < steps; i++) {
        int a = x + (u - x) * i / steps, b = y + (z - y) * i / steps;
        int ax = x + (u - x) * (i + 1) / steps, by = y + (z - y) * (i + 1) / steps;
        int span = (i & 1) ? (size / 3) : size;
        for (int j = -span; j <= span; j++) {
            if (j && std::abs(j) < span - 1)
                continue;
            line(a + j, b, ax + j, by, c);
        }
        h(a - span, b, span * 2 + 1, c);
        h(ax - span, by, span * 2 + 1, c);
        line(a - span, b + 1, ax - span, (by + b) / 2, edge);
    }
}
void Canvas::poly(std::initializer_list<Point> vertices, Ink c) {
    int top = H, bottom = 0;
    for (auto& p : vertices) {
        top = std::min(top, p.y);
        bottom = std::max(bottom, p.y);
    }
    for (int y = std::max(top, 0); y < std::min(bottom, H); y++) {
        int xs[40]{};
        int count = 0;
        Point prev = *(vertices.end() - 1);
        for (auto& p : vertices) {
            if (((p.y > y) != (prev.y > y)) && count < 40) {
                int x = prev.x + (p.x - prev.x) * (y - prev.y) / (p.y - prev.y);
                int i = count++;
                while (i && xs[i - 1] > x) {
                    xs[i] = xs[i - 1];
                    --i;
                }
                xs[i] = x;
            }
            prev = p;
        }
        for (int i = 0; i + 1 < count; i += 2)
            h(xs[i], y, xs[i + 1] - xs[i] + 1, c);
    }
}
void Canvas::glow(int x, int y, int radius, Ink c, int amount, int yradius) {
    if (radius <= 0 || amount <= 0)
        return;
    if (yradius <= 0)
        yradius = radius;
    int top = std::max(0, y - yradius), bottom = std::min(H, y + yradius + 1);
    int start = std::max(0, x - radius), end = std::min(W, x + radius + 1);
    const float ax = 1.f / (radius * radius), ay = 1.f / (yradius * yradius);
    for (int j = top; j < bottom; j++) {
        auto* target = row(j);
        const float base = 1 - (j - y) * (j - y) * ay;
        for (int i = start; i < end; i++) {
            float d = base - (i - x) * (i - x) * ax;
            if (d > 0) {
                const int k = int(d * d * d * amount);
                if (k > 0)
                    target[i] = plus(target[i], scale(c, k));
            }
        }
    }
}
void Canvas::speck(int x, int y, int width, int height, int amount, Dice& rng) {
    for (int j = std::max(0, y); j < std::min(H, y + height); j++)
        for (int i = std::max(0, x); i < std::min(W, x + width); i++) {
            int n = rng.range(-amount, amount);
            Ink& v = row(j)[i];
            v = shift(v, n);
        }
}
void Canvas::grad(int x, int y, int width, int height, Ink a, Ink b) {
    for (int j = 0; j < height; j++)
        h(x, y + j, width, tint(a, b, 255 * j / height));
}
void Canvas::light(int x, int y, Ink col, int energy) {
    glow(x, y, 18, col, energy / 3);
    glow(x, y, 8, col, energy / 2);
    glow(x, y, 3, col, energy);
    dot(x, y, Pearl);
    dot(x + 1, y, col);
}
namespace {
// The glyphs are rasterised by the Windows font mapper once and then
// composited from an in-memory mask, including over animated backgrounds.
constexpr int Cell = 80;
struct Glyph {
    int width = 0, height = 0, advance = 0;
    std::vector<unsigned char> mask;
};
// Original 12-pixel forms for the only Chinese characters that also occur
// in English mode. Keep the creator's name and the language selector legible
// on PCs without the optional Chinese fonts.
bool fallbackIdeograph(Glyph& g, wchar_t ch, int size) {
    struct Shape {
        wchar_t id;
        uint16_t rows[12];
    };
    static constexpr Shape shapes[] = {
        {L'风', {0x000, 0x3fc, 0x204, 0x294, 0x254, 0x224, 0x224, 0x254, 0x494, 0x50d, 0x803, 0x000}},
        {L'子', {0x000, 0x7fc, 0x008, 0x010, 0x060, 0x040, 0xffe, 0x040, 0x040, 0x040, 0x1c0, 0x000}},
        {L'语', {0x400, 0x2fe, 0x010, 0x07c, 0xe24, 0x2fe, 0x200, 0x27c, 0x344, 0x244, 0x07c, 0x000}},
        {L'言', {0x040, 0x020, 0xffe, 0x000, 0x3f8, 0x000, 0x3f8, 0x000, 0x3f8, 0x208, 0x3f8, 0x000}},
    };
    for (const auto& shape : shapes) {
        if (shape.id != ch)
            continue;
        g.advance = g.width = g.height = size;
        g.mask.resize(size * size);
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x)
                g.mask[y * size + x] = (shape.rows[y * 12 / size] & (0x800u >> (x * 12 / size))) ? 255 : 0;
        return true;
    }
    return false;
}
struct FontBank {
    HDC dc = nullptr;
    HBITMAP bmp = nullptr;
    HGDIOBJ oldBmp = nullptr, oldFont = nullptr;
    // Latin UI glyphs use a native proportional face. They must not depend
    // on the optional East Asian font pack being installed.
    HFONT fonts[Cell * 2]{};
    Ink* pixels = nullptr;
    std::unordered_map<unsigned, Glyph> glyphs;
    FontBank() {
        dc = CreateCompatibleDC(nullptr);
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = Cell;
        info.bmiHeader.biHeight = -Cell;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        bmp = CreateDIBSection(dc, &info, DIB_RGB_COLORS, reinterpret_cast<void**>(&pixels), nullptr, 0);
        if (dc && bmp) {
            oldBmp = SelectObject(dc, bmp);
            SetBkMode(dc, OPAQUE);
            SetTextColor(dc, RGB(255, 255, 255));
            SetBkColor(dc, RGB(0, 0, 0));
        }
    }
    ~FontBank() {
        if (dc && oldFont)
            SelectObject(dc, oldFont);
        if (dc && oldBmp)
            SelectObject(dc, oldBmp);
        for (auto font : fonts)
            if (font)
                DeleteObject(font);
        if (bmp)
            DeleteObject(bmp);
        if (dc)
            DeleteDC(dc);
    }
    const Glyph& glyph(wchar_t ch, int size) {
        size = clampi(size, 8, Cell - 4);
        unsigned key = (unsigned(size) << 16) + unsigned(ch);
        auto where = glyphs.try_emplace(key);
        auto& g = where.first->second;
        if (!where.second || !dc || !pixels)
            return g;
        const bool latin = ch < 0x100;
        auto& face = fonts[(latin ? Cell : 0) + size];
        if (!face) {
            bool tiny = size <= 16, big = size >= 34;
            const wchar_t* family = latin ? (big ? L"Georgia" : L"Tahoma")
                                          : (big    ? L"楷体"
                                             : tiny ? L"宋体"
                                                    : L"微软雅黑");
            face = CreateFontW(-size, 0, 0, 0, big ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                               latin ? ANSI_CHARSET : GB2312_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                               tiny ? NONANTIALIASED_QUALITY : ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                               family);
        }
        HGDIOBJ old = SelectObject(dc, face);
        if (!oldFont)
            oldFont = old;
        if (!latin) {
            WORD index = 0xffff;
            if ((GetGlyphIndicesW(dc, &ch, 1, &index, GGI_MARK_NONEXISTING_GLYPHS) == GDI_ERROR ||
                 index == 0xffff) &&
                fallbackIdeograph(g, ch, size))
                return g;
        }
        SIZE ext{};
        GetTextExtentPoint32W(dc, &ch, 1, &ext);
        g.width = std::min(Cell, int(ext.cx) + 3);
        g.height = std::min(Cell, int(ext.cy) + 1);
        g.advance = std::max(int(ext.cx), 1);
        RECT r{0, 0, Cell, Cell};
        ExtTextOutW(dc, 0, 0, ETO_OPAQUE, &r, &ch, 1, nullptr);
        GdiFlush();
        g.mask.resize(g.height * g.width);
        for (int j = 0; j < g.height; j++)
            for (int i = 0; i < g.width; i++)
                g.mask[j * g.width + i] = static_cast<unsigned char>(pixels[j * Cell + i] & 255);
        return g;
    }
};
FontBank& fonts() {
    static FontBank bank;
    return bank;
}
// Five-column glyphs form the tiny technical lettering on equipment.
constexpr unsigned char matrix[][5] = {
    {30, 5, 5, 5, 30},    {31, 21, 21, 21, 10}, {14, 17, 17, 17, 17}, {31, 17, 17, 17, 14}, {31, 21, 21, 21, 17},
    {31, 5, 5, 5, 1},     {14, 17, 21, 21, 29}, {31, 4, 4, 4, 31},    {0, 17, 31, 17, 0},   {8, 16, 16, 16, 15},
    {31, 4, 4, 10, 17},   {31, 16, 16, 16, 16}, {31, 2, 4, 2, 31},    {31, 2, 4, 8, 31},    {14, 17, 17, 17, 14},
    {31, 5, 5, 5, 2},     {14, 17, 17, 25, 30}, {31, 5, 5, 13, 18},   {18, 21, 21, 21, 9},  {1, 1, 31, 1, 1},
    {15, 16, 16, 16, 15}, {7, 8, 16, 8, 7},     {31, 8, 4, 8, 31},    {17, 10, 4, 10, 17},  {1, 2, 28, 2, 1},
    {17, 25, 21, 19, 17}, {14, 17, 17, 17, 14}, {0, 18, 31, 16, 0},   {25, 21, 21, 21, 18}, {17, 21, 21, 21, 10},
    {7, 4, 4, 31, 4},     {23, 21, 21, 21, 9},  {14, 21, 21, 21, 8},  {1, 1, 25, 5, 3},     {10, 21, 21, 21, 10},
    {2, 21, 21, 21, 14},  {16, 8, 4, 2, 1},     {4, 4, 4, 4, 4},      {4, 4, 31, 4, 4},     {0, 0, 16, 0, 0},
    {0, 0, 10, 0, 0},     {17, 10, 4, 10, 17},  {0, 0, 0, 0, 0},      {0, 0, 23, 0, 0},     {2, 1, 21, 5, 2},
    {10, 31, 10, 31, 10}, {0, 0, 31, 0, 0},     {0, 4, 10, 17, 0},    {0, 17, 10, 4, 0}};
int code(char ch) {
    if (ch >= 'A' && ch <= 'Z')
        return ch - 'A';
    if (ch >= '0' && ch <= '9')
        return ch - '0' + 26;
    switch (ch) {
    case '/':
        return 36;
    case '-':
        return 37;
    case '+':
        return 38;
    case '.':
        return 39;
    case ':':
        return 40;
    case 'x':
        return 41;
    case '!':
        return 43;
    case '?':
        return 44;
    case '#':
        return 45;
    case '|':
        return 46;
    case '<':
        return 47;
    case '>':
        return 48;
    default:
        return 42;
    }
}
int span(char ch) {
    return ch == '.' || ch == ':' || ch == ' ' ? 3 : 5;
}
} // namespace
int measure(const wchar_t* str, int size, int space) {
    if (!*str)
        return 0;
    int sum = 0;
    for (; *str; str++)
        sum += fonts().glyph(*str, size).advance + space;
    return sum - space;
}
void WrappedText::append(const wchar_t* text, int size, int width) {
    while (*text) {
        while (*text == ' ')
            ++text;
        if (!*text)
            break;
        if (count >= int(std::size(lines))) {
            overflow = true;
            return;
        }
        auto& row = lines[count++];
        int n = 0, used = 0, breakAt = 0;
        while (text[n] && n < int(std::size(row)) - 1) {
            int advance = fonts().glyph(text[n], size).advance;
            if (used + advance > width)
                break;
            if (text[n] == ' ')
                breakAt = n;
            else if (text[n] > 255 && text[n] != L'「' && text[n + 1] != L'」' && text[n + 1] != L'。' &&
                     text[n + 1] != L'，')
                breakAt = n + 1;
            used += advance;
            ++n;
        }
        if (n == 0) {
            overflow = true;
            return;
        }
        if (text[n] && text[n] != ' ' && breakAt > 0)
            n = breakAt;
        std::copy_n(text, n, row);
        row[n] = 0;
        text += n;
    }
}
void Canvas::text(int x, int y, const wchar_t* str, Ink color, int size, Align side, int space, int opacity) {
    if (side != Align::Left)
        x -= measure(str, size, space) / (side == Align::Right ? 1 : 2);
    for (; *str; str++) {
        auto& font = fonts().glyph(*str, size);
        for (int j = 0; j < font.height; j++)
            for (int i = 0; i < font.width; i++) {
                int a = font.mask[j * font.width + i];
                if (a)
                    dot(x + i, y + j, color, a * opacity / 255);
            }
        x += font.advance + space;
    }
}
int microWidth(const char* str, int track, int zoom) {
    int size = 0;
    for (; *str; str++)
        size += (span(*str) + track) * zoom;
    return size ? size - track * zoom : 0;
}
void Canvas::micro(int x, int y, const char* str, Ink color, Align side, int track, int zoom) {
    if (side != Align::Left)
        x -= microWidth(str, track, zoom) / (side == Align::Right ? 1 : 2);
    for (; *str; str++) {
        auto& glyph = matrix[code(*str)];
        int length = span(*str), off = (5 - length) / 2;
        for (int i = 0; i < length; i++)
            for (int j = 0; j < 5; j++)
                if (glyph[off + i] & (1 << j))
                    rect(x + i * zoom, y + j * zoom, zoom, zoom, color);
        x += (length + track) * zoom;
    }
}

} // namespace tide
