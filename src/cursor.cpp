#include "platform.hpp"
#include <array>

namespace tide {
// A barbed brass sounding spear with a luminous glass centre. Its first
// pixel is also the hotspot. The dark edge keeps it legible over paper.
uint32_t cursorPixel(int x, int y, bool hot) {
    static constexpr const char* form[] = {"##................", "#ww##.............", "#wccw##...........",
                                           ".#wctcw##.........", ".#ctttcg###.......", "..#wcttggww##.....",
                                           "..#cctg###ggg#....", "...#wggg##..##....", "...#gg#gww#.......",
                                           "....#w##wgg#......", "....#wg##gga#.....", ".....#g#.#gag#....",
                                           ".....#g#..#ggw#...", "......##...#wwc#..", "............#cc#..",
                                           ".............##...", "..................", ".................."};
    static_assert(std::size(form) == CursorSize);
    if (unsigned(x) >= CursorSize || unsigned(y) >= CursorSize)
        return 0;
    switch (form[y][x]) {
    case '#':
        return 0xff08131e;
    case 'w':
        return 0xfffff3cc;
    case 'c':
        return hot ? 0xffffcc51 : 0xff81ffed;
    case 't':
        return hot ? 0xffed6328 : 0xff228887;
    case 'g':
        return 0xffe8ac53;
    case 'a':
        return 0xff93422e;
    default:
        return 0;
    }
}
HCURSOR makePointer(int scale, bool hot) {
    int n = CursorSize * scale;
    BITMAPINFO info{};
    auto& h = info.bmiHeader;
    h.biSize = sizeof h;
    h.biWidth = n;
    h.biHeight = -n;
    h.biPlanes = 1;
    h.biBitCount = 32;
    uint32_t* data = nullptr;
    auto color = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, reinterpret_cast<void**>(&data), nullptr, 0);
    if (!color)
        return nullptr;
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++)
            data[y * n + x] = cursorPixel(x / scale, y / scale, hot);
    auto mask = CreateBitmap(n, n, 1, 1, nullptr);
    HCURSOR result = nullptr;
    if (mask) {
        ICONINFO icon{};
        icon.hbmMask = mask;
        icon.hbmColor = color;
        result = CreateIconIndirect(&icon);
        DeleteObject(mask);
    }
    DeleteObject(color);
    return result;
}
} // namespace tide
