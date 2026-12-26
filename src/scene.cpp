#include "paint.hpp"
#include <cmath>
#include <cstring>
#include <cstdio>

namespace tide {
namespace {
using namespace art;
void vignette(Canvas& c, int depth) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float z = sq((x - 240) * .00417f) + sq((y - 136) * .00735f);
            auto& color = c.row(y)[x];
            color = tint(color, 0x01030b, ir(z * z * depth));
        }
}
void beam(Canvas& c, int x, int y, int drift, int len, int width, Ink color, int amount) {
    for (int j = 0; j < len; j++) {
        int alpha = amount * (len - j) / len;
        int u = x + j * drift / len, w = width + width * j / len;
        c.wash(u - w / 2, y + j, w, 1, color, alpha);
        c.wash(u - w / 4, y + j, w / 2, 1, color, alpha / 3);
    }
}
void clouds(Canvas& c, Dice& d, int top, int bottom, Ink a, int n) {
    for (int i = 0; i < n; i++) {
        int x = d.range(-55, W), y = d.range(top, bottom), len = d.range(12, 124);
        c.wash(x, y, len, d.range(1, 4), a, d.range(10, 60));
        c.wash(x + 9, y - 2, len / 2, 2, a, d.range(20, 57));
    }
}
void iron(Canvas& c, int x, int y, int w, int height, Ink base, Ink rim) {
    c.rect(x, y, w, height, base);
    c.h(x, y, w, rim);
    c.v(x, y, height, rim);
    c.v(x + w - 2, y + 1, height - 1, scale(rim, 145));
    c.h(x + 1, y + height - 2, w - 2, scale(rim, 142));
    for (int i : {x + 2, x + w - 4})
        for (int j : {y + 2, y + height - 4}) {
            c.h(i, j, 2, scale(rim, 169));
            c.dot(i, j, rim);
        }
}
void arch(Canvas& c, int x, int base, int w, int h, Ink interior, Ink rim, bool panes) {
    int r = w / 2, y = base - h;
    c.oval(x, y, r, r, rim);
    c.rect(x - r, y, w + 1, h, rim);
    c.oval(x, y, r - 4, r - 4, interior);
    c.rect(x - r + 4, y, w - 7, h, interior);
    c.ring(x, y, r - 2, r - 2, scale(rim, 167));
    c.rect(x - r + 3, y, w - 5, h, interior);
    c.h(x - r - 4, y, w + 9, rim);
    if (panes) {
        for (int j = -r + 10; j < r; j += 13) {
            int dy = ir(std::sqrt(float(r * r - j * j)));
            c.rect(x + j, y - dy + 2, 2, h + dy - 2, rim);
        }
        for (int v = y + 14; v < base; v += 19)
            c.h(x - r, v, w, rim);
        c.rect(x - 2, y - r, 4, h + r, rim);
        c.line(x - r + 3, y, x, y - r + 5, rim);
        c.line(x, y - r + 5, x + r - 3, y, rim);
    }
}
void cables(Canvas& c, Dice& d, int count, Ink dark, Ink edge, int sag) {
    for (int i = 0; i < count; i++) {
        int a = d.range(-54, W), b = a + d.range(59, 239), start = d.range(-33, 34), end = d.range(-23, 28),
            y = d.range(46, sag);
        c.curve(a, start, (a + b) / 2, y, b, end, dark, 241, i % 3 ? 1 : 2);
        if (i % 3 == 0)
            c.curve(a, start + 4, (a + b) / 2, y + 4, b, end + 4, edge, 161);
        if (i % 5 == 0) {
            int mid = (a + b) / 2, v = (y * 2 + start + end) / 4;
            c.v(mid, v, 13, dark);
            c.rect(mid - 2, v + 12, 5, 5, dark);
            c.h(mid - 1, v + 16, 3, edge);
        }
    }
}
void wiretower(Canvas& c, int x, int y, int height, Ink shade, Ink rim) {
    int w = height / 9, top = y - height;
    for (int s : {-1, 1}) {
        c.line(x + s * w, y, x + s, top, shade);
        c.line(x + s * w + s, y, x + 2 * s, top, shade);
    }
    for (int i = 0; i < 7; i++) {
        int v = top + height * i / 7, d = ir((i + 1) * w / 7.f);
        c.h(x - d, v, d * 2 + 1, shade);
        c.line(x - d, v, x + d, v + height / 7, shade);
        c.line(x + d, v, x - d, v + height / 7, shade);
    }
    c.v(x, top - 22, 24, shade);
    c.h(x - 11, top + 7, 23, shade);
    c.h(x - 15, top + 11, 31, shade);
    c.dot(x, top - 22, rim);
    c.glow(x, top - 22, 7, rim, 68);
}
void shore(Canvas& c, const Room& r, Dice& d, const Palette& a, bool english) {
    c.grad(0, 0, W, 191, 0x08132a, 0x326175);
    c.glow(296, 112, 161, 0x438393, 84);
    c.oval(292, 90, 38, 38, 0x699195);
    c.glow(292, 90, 87, 0x6bb4b3, 85);
    clouds(c, d, 52, 168, 0x11203d, 70);
    city(c, d, 205, 2, 0x193347, 0x284e5e, false);
    city(c, d, 198, 1, 0x102535, 0x233848, true);
    c.grad(0, 199, W, 68, 0x1a3948, 0x0c1828);
    for (int j = 0; j < 80; j++)
        c.h(d.range(-32, W), d.range(200, 232), d.range(3, 29), d.range(0, 3) ? 0x214753 : 0x31505b);
    wiretower(c, 124, 204, 90, 0x0d2130, 0xe98c5d);
    for (int i = 0; i < 3; i++)
        c.curve(-22, 114 + i * 6, 74, 160 + i * 8, 124, 127 + i * 6, 0x0e1d2e);
    if (r.id == 0) {
        for (int i : {38, 159, 399, 455}) {
            int top = d.range(56, 126);
            c.rect(i, top, 5, 218 - top, 0x0a1521);
            c.h(i - 5, top + 7, 17, 0x0a1521);
            c.rect(i - 4, top + 6, 13, 3, 0x0a1521);
            c.v(i, top + 1, 217 - top, 0x233644);
        }
        c.curve(39, 80, 101, 156, 160, 84, 0x061423, 250, 2);
        c.curve(161, 85, 291, 157, 400, 70, 0x061423, 250, 2);
        c.curve(163, 87, 276, 184, 404, 70, 0x0d1924);
        c.chain(400, 75, 400, 139, 1, Black, a.rim);
        lamp(c, 400, 142, 0xff9b53);
        c.v(49, 95, 41, Black);
        lamp(c, 49, 140, 0xffbc64);
        c.poly({{276, 188}, {348, 186}, {322, 199}, {290, 199}}, 0x0a1d2c);
        c.rect(301, 175, 20, 13, 0x0a1d2c);
        c.h(299, 175, 25, a.rim);
        c.v(313, 141, 34, Black);
        c.line(313, 144, 336, 187, Black);
        c.line(313, 157, 284, 187, Black);
        c.h(305, 181, 5, 0xb68460);
        c.rect(72, 189, 21, 29, 0x10202a);
        c.h(70, 189, 25, 0x4c5051);
        c.v(81, 198, 15, 0x84433b);
        c.h(76, 205, 10, 0x84433b);
    } else if (r.id == 1) {
        for (int i : {90, 329}) {
            iron(c, i, 20, 20, 212, 0x0d1b29, a.rim);
            iron(c, i - 5, 135, 30, 12, 0x122333, a.rim);
            iron(c, i - 5, 189, 30, 29, 0x101925, a.rim);
        }
        c.rect(82, 30, 276, 24, a.rock);
        c.rect(68, 46, 303, 12, Black);
        c.h(70, 48, 300, a.rim);
        c.h(84, 34, 269, a.fern);
        c.rect(190, 42, 96, 26, Black);
        c.box(192, 44, 92, 22, a.rim);
        if (english)
            c.micro(238, 52, "WUTING PIER", 0xc9ad80, Align::Center, 2);
        else
            c.text(238, 48, L"雾 汀 渡", 0xc9ad80, 14, Align::Center, 2);
        c.chain(112, 51, 112, 85, 1, Black, a.rim);
        lamp(c, 112, 88, Gold);
        c.chain(329, 51, 329, 105, 1, Black, a.rim);
        lamp(c, 329, 108, Gold);
        c.curve(94, 60, 225, 131, 338, 58, Black);
    } else {
        c.clear(0x0b1927);
        cobble(c, d, 0, 0, W, H, 0x0d2030, 0x294352);
        for (int i = 0; i < 5; i++) {
            int u = 43 + i * 98;
            arch(c, u, 217, 82, 135, 0x1f4452, 0x0d1825, true);
            c.glow(u, 112, 73, 0x3e97a5, 73, 125);
            beam(c, u, 50, 33, 148, 21, 0x81c4bb, 27);
        }
        for (int i = 0; i < 8; i++) {
            int x = 49 + 52 * i;
            iron(c, x, 151, 31, 62, 0x12212b, 0x34505a);
            c.rect(x + 3, 156, 25, 19, Black);
            for (int j = 0; j < 16; j++)
                c.rect(x + 6 + (j % 4) * 5, 159 + (j / 4) * 4, 3, 2,
                       d.range(0, 4)   ? a.rim
                       : d.range(0, 2) ? 0xa86447
                                       : 0x528a6f);
            for (int j = 0; j < 5; j++)
                c.h(x + 6, 186 + j * 4, 18, a.rock);
        }
        c.rect(135, 43, 210, 19, 0x0a1823);
        c.h(135, 62, 210, a.rim);
        c.micro(240, 51, "W   /   WUTING   03.17   /   E", 0x95b9ab, Align::Center, 2);
        for (int i : {73, 407}) {
            c.chain(i, 0, i, 113, 1, Black, a.rim);
            lamp(c, i, 117, Gold);
            c.glow(i, 126, 50, 0xff8e42, 49);
        }
    }
}
void reeds(Canvas& c, const Room& r, Dice& d, const Palette& a) {
    int m = r.motif;
    for (int i = -1; i < 6; i++) {
        int w = m % 2 ? 94 : 115, x = i * w + int(mix(m) % 69);
        arch(c, x, 225, w - 7, d.range(111, 137), tint(a.fog, a.haze, d.range(35, 163)), 0x0b252a, true);
        c.glow(x, d.range(74, 123), 60, 0x4fcd87, d.range(32, 60), 90);
    }
    for (int i = 0; i < 31; i++) {
        int x = d.range(0, W), height = d.range(15, 119);
        spray(c, d, x, 226, height, 0x103333, 0x1c4c3e);
    }
    for (int i = 0; i < 7; i++) {
        int x = d.range(-30, W + 30), dx = d.range(-70, 70), width = d.range(4, 11);
        Ink shade = d.range(0, 2) ? 0x081f25 : 0x112f2b;
        c.curve(x, 0, x - dx, 113, x + dx, 236, shade, 236, width);
        c.curve(x, 0, x - dx - 2, 109, x + dx - 3, 236, a.rim, 117);
        c.curve(x - dx / 3, 90, x - dx - 5, 49, x + dx, 19, shade, 216, 3);
        for (int j = 0; j < 20; j++) {
            int v = d.range(3, 102), u = ir(x - 2 * dx * (v / 236.f) + 3 * dx * sq(v / 236.f));
            c.oval(u + d.range(-13, 13), v, d.range(4, 15), d.range(2, 8), shade, 185);
        }
    }
    if (m == 1 || m == 2 || m == 10) {
        int count = m == 2 ? 2 : m == 10 ? 4 : 3;
        for (int j = 0; j < count; j++) {
            int x = W * (j + 1) / (count + 1), h = 100 + d.range(-12, 24);
            c.rect(x - 32, h - 19, 65, 108, 0x0c2026);
            c.rect(x - 28, h - 16, 57, 98, 0x143c37);
            c.oval(x, h - 15, 28, 8, 0x235039);
            c.oval(x, h + 81, 28, 8, 0x101e26);
            c.glow(x, h + 33, 39, 0x83d85b, 70, 78);
            c.oval(x, h + 31, 15, 21, 0x11282a);
            for (int i = -1; i < 3; i++)
                c.curve(x + i * 4, h + 35, x + i * 21, h + 62, x - i, h + 77, 0x11252a, 255, 2);
            c.ring(x, h + 23, 11, 9, 0x34674a);
            c.h(x - 5, h + 24, 11, 0xabb854);
            c.v(x - 21, h - 12, 76, 0x427852);
            c.v(x - 18, h + 11, 42, 0x315d47);
            for (int i = 0; i < 3; i++)
                iron(c, x - 33, h - 21 + 49 * i, 67, 7, a.rock, a.rim);
            for (int i = 0; i < 6; i++)
                c.dot(x + d.range(-19, 19), h + d.range(-8, 72), a.lit, 94);
        }
    } else if (m == 3 || m == 7) {
        for (int x : {55, 173, 307, 425}) {
            if (m == 3) {
                iron(c, x - 23, 105, 46, 90, a.dark, a.rim);
                for (int i = -1; i <= 1; i++) {
                    c.v(x + i * 11, 115, 49, 0x6f6746);
                    c.h(x + i * 11 - 2, 162, 5, 0x565837);
                    c.line(x + i * 11, 116, x + i * 11 + 5, 111, 0xb48a5a);
                }
                c.h(x - 18, 168, 36, a.rim);
            } else {
                c.rect(x - 30, 183, 60, 11, 0x555e4b);
                c.rect(x - 28, 182, 20, 5, 0x98895e);
                c.v(x - 31, 161, 55, 0x526451);
                c.v(x + 30, 173, 43, 0x526451);
                c.rect(x - 21, 194, 3, 22, a.rock);
                c.rect(x + 18, 194, 3, 22, a.rock);
                c.h(x - 32, 194, 64, a.rim);
                c.v(x + 26, 121, 66, a.rim);
                c.h(x + 14, 121, 15, a.rim);
                c.rect(x + 12, 122, 7, 14, 0x805a46);
                c.curve(x + 15, 137, x + 32, 185, x - 2, 182, 0x632d26);
            }
        }
    } else if (m == 4 || m == 5 || m == 8) {
        for (int j = 0; j < 5; j++) {
            int x = 50 + j * 90, v = d.range(78, 132);
            c.chain(x, 0, x, v, 2, a.dark, a.rim);
            c.oval(x, v + 11, 20, 11, 0x0d292b);
            c.oval(x, v + 52, 20, 8, 0x071820);
            c.ring(x, v + 53, 21, 7, 0x33604d);
            c.oval(x, v + 39, 9, 13, 0x0c2026);
            for (int i = -16; i <= 16; i += 8)
                c.v(x + i, v + 13, 40, 0x385c42);
            c.h(x - 21, v + 11, 42, a.dark);
            c.h(x - 20, v + 14, 40, 0x476446);
        }
    } else if (m == 9) {
        for (int i = 0; i < 5; i++)
            iron(c, 42 + i * 89, 0, 34, 232, a.rock, a.rim);
        gears(c, 222, 139, 60, a.rock, a.rim);
    }
    int origin = 85 + int(mix(m) % 272);
    for (int i = 0; i < 6; i++)
        beam(c, origin - 35 + i * 19, -15, -78, 215, 3 + d.range(1, 14), 0x93eda2, d.range(20, 45));
    for (int j = 0; j < 65; j++) {
        int x = d.range(0, W);
        spray(c, d, x, 224, d.range(14, 65), a.rock, a.rim);
    }
}
void kiln(Canvas& c, const Room& r, Dice& d, const Palette& a) {
    int m = r.motif;
    c.grad(0, 0, W, H, 0x150f1d, 0x6a2725);
    for (int i = 0; i < 8; i++) {
        int x = i * 70 - 9;
        iron(c, x, 0, d.range(28, 51), 215, 0x331927, 0x683333);
        for (int j = 0; j < 9; j++)
            c.h(x + 3, 52 + j * 11, d.range(12, 23), 0x1a1020);
        c.rect(x + 17, d.range(65, 90), 5, 85, 0x793126);
    }
    for (int i = 0; i < 10; i++) {
        int x = d.range(3, W), v = d.range(28, 215), rad = d.range(14, 50);
        gears(c, x, v, rad, 0x1c1120, 0x6b352a);
    }
    for (int i = 0; i < 4; i++) {
        int v = d.range(30, 158), height = d.range(7, 17);
        iron(c, 0, v, W, height, 0x251421, 0x6b342d);
        for (int x = d.range(11, 45); x < W; x += 68)
            iron(c, x, v - 2, 9, height + 4, 0x34212d, 0x874236);
    }
    if (m == 1 || m == 4 || m == 9) {
        for (int i = 0; i < 5; i++) {
            int x = 35 + 91 * i;
            iron(c, x - 9, 0, 28, 220, 0x2e1c24, 0x78443a);
            c.rect(x - 5, 11, 8, 204, 0x4b2526);
            int y = 100 + d.range(-24, 22);
            iron(c, x - 13, y, 36, 12, 0x342029, 0xb35836);
            gears(c, x + 4, y + 5, 22, 0x682727, 0xcb673d);
        }
    } else if (m == 3 || m == 7 || m == 8) {
        for (int i = 0; i < 7; i++) {
            int x = 19 + i * 65;
            iron(c, x, 84, 53, 115, 0x291722, 0x704032);
            if (m == 7) {
                c.oval(x + 26, 118, 21, 21, 0x120d16);
                c.ring(x + 26, 118, 21, 21, a.rim);
                for (int j = 0; j < 5; j++)
                    c.ring(x + 26, 118, 18 - j * 3, 18 - j * 3, 0x442225);
                c.oval(x + 26, 118, 5, 5, 0x773227);
                for (int j = 0; j < 6; j++)
                    c.h(x + 8, 153 + j * 5, 38, a.rim);
            } else {
                c.rect(x + 5, 90, 43, 51, 0x100c17);
                c.oval(x + 26, 105, 9, 10, 0x784332);
                c.rect(x + 20, 102, 13, 6, 0x19121b);
                c.poly({{x + 16, 116}, {x + 36, 116}, {x + 42, 139}, {x + 11, 139}}, 0x55302b);
                for (int j = 0; j < 3; j++)
                    iron(c, x + 4, 144 + j * 16, 45, 14, 0x261323, 0x503033);
            }
        }
    } else {
        for (int i = 0; i < 3; i++) {
            int x = 69 + i * 170;
            arch(c, x, 205, 75, 96, 0x731d1b, 0x180f1c, false);
            c.oval(x, 119, 28, 30, 0x96301c);
            c.glow(x, 155, 63, 0xff7022, 165, 90);
            c.glow(x, 177, 42, 0xffb329, 107, 52);
            for (int j = -30; j <= 30; j += 9)
                c.rect(x + j, 101, 4, 102, 0x1b0e1b);
            c.rect(x - 36, 155, 73, 4, 0x1b101c);
        }
    }
    for (int v : {64, 196}) {
        c.rect(0, v, W, 7, a.dark);
        c.h(0, v, W, a.rim);
        for (int i = 0; i < W; i += 17)
            c.v(i, v - 19, 20, 0x211020);
        c.h(0, v - 19, W, 0x1c101b);
    }
    for (int j : {38, 438}) {
        c.glow(j, 145, 70, 0xc84626, 90);
        c.rect(j, 154, 6, 60, 0x1a1018);
        c.h(j - 4, 155, 15, 0x9e4532);
        c.v(j + 1, 117, 41, 0x67372a);
    }
    clouds(c, d, 121, 225, 0x782720, 53);
}

void deep(Canvas& c, const Room& r, Dice& d, const Palette& a, bool english) {
    int m = r.motif;
    c.grad(0, 0, W, 211, 0x100e29, 0x574478);
    c.glow(276, 86, 116, 0x6c73cb, 117, 155);
    c.oval(276, 90, 44, 44, 0x9287ad, 101);
    c.ring(276, 90, 46, 46, 0xbd7eb8, 93);
    city(c, d, 169, 2, 0x282448, 0x45436d, true);
    clouds(c, d, 119, 180, 0x826195, 57);
    city(c, d, 211, 2, 0x14152d, 0x352b50, true);
    if (m == 0 || m == 7 || m == 8) {
        for (int u = 0; u < 5; u++) {
            int x = -5 + u * 100;
            iron(c, x, 117, 98, 72, 0x17152c, 0x45304c);
            c.rect(x + 5, 127, 88, 36, 0x322343);
            for (int j = 0; j < 4; j++) {
                c.rect(x + 9 + j * 21, 132, 17, 25, 0x715065);
                c.rect(x + 9 + j * 21, 132, 17, 4, 0x2b1e33);
                c.oval(x + 16 + j * 21, 150, 5, 7, 0x241629);
            }
            c.h(x, 172, 96, a.rim);
            c.rect(x + 3, 185, 92, 7, Black);
            c.oval(x + 23, 191, 9, 9, Black);
            c.oval(x + 72, 191, 9, 9, Black);
        }
        c.rect(0, 198, W, 7, 0x0b0b1c);
    } else if (m == 1 || m == 2) {
        for (int sign : {-1, 1}) {
            for (int j = 0; j < 14; j++) {
                int x = 240 + sign * (202 - j * 12);
                Ink color = (j % 3 == 1) ? 0x39132e : j % 3 == 0 ? 0x621f43 : 0x230f2d;
                c.poly({{x - 14, 0}, {x + 13, 0}, {x + sign * 79, 209}, {x + sign * 53, 209}}, color);
            }
        }
        for (int i = 0; i < 5; i++) {
            int x = 180 + i * 30, y = 58 + (i % 2) * 18;
            c.v(x, 0, y, a.dark);
            c.oval(x, y, 11, 15, 0xaaa1a6);
            c.oval(x - 4, y - 1, 3, 4, 0x140d23);
            c.oval(x + 4, y - 1, 3, 4, 0x140d23);
            c.oval(x, y + 8, 3, 4, 0x44172d);
            c.dot(x - 4, y - 1, Blood);
        }
        for (int j = 0; j < 2; j++)
            for (int x = 0; x < W + 18; x += 24) {
                int y = 177 + j * 18;
                c.oval(x + j * 10, y, 10, 11, 0x161029);
                c.rect(x + j * 10 - 10, y, 21, 18, 0x161029);
                c.ring(x + j * 10, y, 9, 10, 0x422540);
            }
    } else if (m == 3) {
        for (int i = 0; i < 10; i++) {
            int x = 24 + 48 * i, y = d.range(67, 123), radius = d.range(12, 27);
            c.v(x, 0, y, Black);
            c.oval(x, y, radius, radius, a.dark);
            c.ring(x, y, radius - 1, radius - 1, a.fern);
            for (int j = 0; j < 12; j++)
                c.dot(x + ir((radius - 4) * std::sin(j * Tau / 12)), y + ir((radius - 4) * std::cos(j * Tau / 12)),
                      a.lit);
            c.line(x, y, x + radius - 5, y + radius / 5, a.lit);
            c.line(x, y, x + 2, y + radius / 2, a.fern);
        }
    } else if (m == 5) {
        iron(c, 102, 70, 274, 85, 0x1b1936, 0x6e5272);
        c.rect(106, 74, 266, 77, 0x1e283c);
        c.text(245, 90, english ? L"17 September    Heavy rain" : L"九月十七日　　大雨", 0x8c8c91, 14,
               Align::Center, english ? 1 : 2);
        for (int j = 0; j < 8; j++) {
            int x = j * 63;
            c.rect(x, 173, 53, 7, 0x34263e);
            c.h(x, 173, 53, a.fern);
            c.rect(x + 5, 180, 4, 38, Black);
            c.rect(x + 43, 180, 4, 38, Black);
        }
    } else {
        for (int x : {43, 169, 371}) {
            int y = d.range(32, 68);
            c.rect(x, y, 4, 220 - y, a.dark);
            c.h(x - 17, y + 5, 36, Black);
            c.rect(x - 13, y + 9, 29, 51, 0x29162b);
            c.box(x - 11, y + 11, 25, 47, a.fern);
            if (english) {
                const char* sign = x == 43 ? "SCHOOL" : x == 169 ? "RAIL" : "LAST";
                int top = y + (x == 43 ? 15 : 22);
                while (*sign) {
                    char letter[]{*sign++, 0};
                    c.micro(x + 1, top, letter, 0xdf6b8b, Align::Center);
                    top += 7;
                }
            } else {
                c.text(x + 1, y + 17, x == 43 ? L"学" : x == 169 ? L"月" : L"末", 0xdf6b8b, 16, Align::Center);
                c.text(x + 1, y + 37, x == 43 ? L"校" : x == 169 ? L"台" : L"班", 0xdf6b8b, 16, Align::Center);
            }
            c.glow(x, y + 34, 36, 0xe63c67, 93);
        }
    }
    for (int i = 0; i < 6; i++)
        beam(c, 201 + i * 45, -15, -104, 227, 13, 0x8f8dee, 20);
}
void tower(Canvas& c, const Room& r, Dice& d, const Palette& a) {
    int m = r.motif;
    if (r.zone == Zone::Sky) {
        c.grad(0, 0, W, 214, 0x1a1c3c, 0xe28761);
        c.glow(279, 150, 134, 0xf36e4a, 70);
        c.oval(279, 150, 35, 35, 0xffb369);
        c.oval(287, 142, 33, 34, 0x241d32);
        c.ring(283, 147, 41, 41, 0xde7953, 126);
        clouds(c, d, 60, 174, 0x412134, 71);
        city(c, d, 223, 1, 0x24192b, 0x55405a, false);
        for (int i : {34, 127, 374, 445})
            wiretower(c, i, 216, d.range(91, 151), 0x211626, Blood);
        c.curve(34, 89, 158, 192, 240, 89, a.dark);
        c.curve(240, 89, 328, 191, 444, 60, a.dark);
        c.v(240, 31, 68, a.dark);
        c.h(215, 34, 51, a.dark);
        c.h(221, 42, 39, a.dark);
        c.v(240, 11, 20, Blood);
        return;
    }
    c.grad(0, 0, W, H, 0x0c1125, 0x383444);
    for (int i = -1; i < 6; i++)
        arch(c, 48 + 96 * i, 226, 80, 126, 0x47465a, 0x14182b, true);
    c.glow(240, 105, 178, 0x9aa7ad, 78);
    c.oval(240, 126, 101, 101, 0x121527);
    c.oval(240, 126, 90, 90, 0x333449);
    for (int rad : {76, 81, 92, 99, 101})
        c.ring(240, 126, rad, rad, 0xad8557, 148);
    for (int i = 0; i < 60; i++) {
        float angle = Tau * i / 60;
        int k = i % 5 == 0 ? 74 : 82;
        c.line(240 + ir(std::cos(angle) * k), 126 + ir(std::sin(angle) * k), 240 + ir(std::cos(angle) * 88),
               126 + ir(std::sin(angle) * 88), a.fern);
    }
    gears(c, 240, 126, 66, 0x171b29, a.fern);
    c.line(240, 126, 312, 141, Gold);
    c.line(240, 127, 312, 142, a.dark);
    c.line(240, 126, 249, 184, 0xdd8e56);
    for (int x : {19, 99, 373, 451}) {
        int v = d.range(66, 116);
        c.chain(x, 0, x, v, 3, Black, a.fern);
        c.chain(x - 10, 0, x - 10, v - 8, 1, Black, a.rim);
        if (m == 1 || m == 3) {
            iron(c, x - 19, v, 38, 82, a.dark, a.rim);
            for (int j = 0; j < 5; j++)
                iron(c, x - 21, v + 6 + j * 14, 42, 7, a.rock, a.fern);
        } else
            bell(c, x, v + 34, 37, 0xb29764, false);
    }
    for (int i = 0; i < 6; i++)
        beam(c, 85 + i * 48, 0, 42, 221, 15, 0xf1c795, 25);
}
void postOffice(Canvas& c, const Room& r, Dice& d, const Palette& a, bool english) {
    int m = r.motif;
    Ink glow = m == 3 ? 0xbf3537 : m == 5 ? 0x2490ba : 0xd99150;
    c.grad(0, 0, W, H, 0x0b101c, 0x575153);
    for (int i = 0; i < 7; i++) {
        int x = 6 + i * 69;
        if ((m == 1 && i == 3) || (m == 2 && i % 2 == 0) || m == 4) {
            arch(c, x + 26, 218, 61, 121, 0x66656b, 0x222531, true);
            c.glow(x + 25, 136, 75, glow, 89, 134);
        } else {
            iron(c, x, 51, 62, 151, 0x211d24, 0x4b4743);
            for (int j = 0; j < 22; j++) {
                int u = x + 4 + (j % 2) * 27, v = 59 + (j / 2) * 12;
                auto color = d.range(0, 2) ? 0x353138 : 0x42383b;
                c.rect(u, v, 26, 11, color);
                c.h(u + 1, v, 24, 0x5e5248);
                c.h(u + 7, v + 5, 11, 0x140f17);
                c.h(u + 8, v + 7, 9, 0x75604b);
                if (!d.range(0, 10)) {
                    c.rect(u + 3, v + 4, 19, 9, 0xb39270);
                    c.line(u + 3, v + 4, u + 12, v + 9, 0x634948);
                    c.line(u + 12, v + 9, u + 21, v + 4, 0x634948);
                    c.rect(u + 11, v + 8, 3, 2, 0x712a2c);
                }
            }
        }
    }
    for (int i = 0; i < 5; i++)
        beam(c, 134 + i * 83, 0, -58, 206, 23, glow, 47);
    for (int i = 0; i < 3; i++) {
        int x = 53 + i * 190, y = d.range(59, 100);
        c.v(x, 0, y, Black);
        c.oval(x, y, 13, 4, a.dark);
        c.h(x - 8, y + 3, 16, 0xd9b783);
        c.glow(x, y + 8, 38, glow, 103);
    }
    for (int i = 0; i < 24; i++) {
        int x = d.range(0, W), y = d.range(197, 225);
        c.rect(x, y, 17, 11, 0x66594c);
        c.h(x + 1, y + 1, 14, 0x92775e);
        c.line(x, y, x + 9, y + 5, 0x3f2b2d);
        c.line(x + 9, y + 5, x + 16, y, 0x3f2b2d);
    }
    if (m == 1) {
        c.rect(162, 50, 156, 30, Black);
        c.box(164, 52, 152, 26, 0x8a745d);
        c.text(240, 58, english ? L"WUTING POST" : L"雾 汀 邮 政", 0xe2c791, 14, Align::Center, 2);
        c.glow(240, 68, 90, glow, 60, 32);
    }
    if (m == 3 || m == 5)
        c.glow(m == 3 ? 100 : 380, 123, 178, glow, 68);
}
void corners(Canvas& c, Dice& d, const Palette& a, int depth) {
    for (int i = 0; i < 92; i++) {
        int x = d.range(-12, W + 12);
        int shade = clampi(std::abs(x - 240) - 121, 1, 118);
        int width = d.range(4, 26), rise = d.range(1, depth) + shade / 5;
        c.oval(x, 1, width, rise, a.dark);
        if (!d.range(0, 3))
            c.v(x, rise - 1, d.range(3, 19), a.dark);
    }
}
} // namespace

void Renderer::staticRoom(Canvas& c, const Room& r) {
    const auto& a = palette(r.zone);
    Dice d{mix(uint32_t(13993 + 91 * r.id))};
    c.grad(0, 0, W, H, a.air, a.haze);
    switch (r.zone) {
    case Zone::Mail:
        postOffice(c, r, d, a, backLanguage == Language::English);
        break;
    case Zone::Shore:
        shore(c, r, d, a, backLanguage == Language::English);
        break;
    case Zone::Reed:
        reeds(c, r, d, a);
        break;
    case Zone::Kiln:
        kiln(c, r, d, a);
        break;
    case Zone::Deep:
        deep(c, r, d, a, backLanguage == Language::English);
        break;
    case Zone::Tower:
    case Zone::Sky:
        tower(c, r, d, a);
        break;
    }
    c.wash(0, 0, W, H, a.air, r.boss ? 91 : 35);
    for (int y = 155; y < Water; y++)
        c.wash(0, y, W, 1, a.fog, (y - 155) * 64 / 89);
    if (r.zone != Zone::Sky && r.id > 0) {
        cables(c, d, 9, a.dark, a.rim, 113);
        if (r.zone != Zone::Shore)
            corners(c, d, a, 14);
        for (int i = 0; i < 18; i++) {
            int x = d.range(0, W), y = d.range(-29, 15);
            if (r.zone == Zone::Reed)
                spray(c, d, x, y, d.range(29, 79), a.dark, a.rim, 1);
            else
                c.v(x, y, d.range(27, 64), a.dark);
        }
        for (int sign = 0; sign < 2; sign++) {
            int u = sign ? W - 17 : 0;
            iron(c, u, -7, 17, 236, a.dark, a.rock);
            for (int j = 0; j < 4; j++)
                iron(c, u - 3, j * 50 + 12, 23, 10, a.rock, a.rim);
            if (r.zone == Zone::Reed)
                for (int j = 0; j < 7; j++) {
                    int x = u + d.range(2, 18);
                    spray(c, d, x, d.range(0, 139), d.range(16, 59), a.dark, a.rim, 1);
                }
        }
    }
    for (auto& f : r.floors)
        if (f.kind == Kind::Land) {
            for (int x = f.x + 5; x < f.x + f.w - 9; x += d.range(16, 36)) {
                if (r.zone == Zone::Reed || r.zone == Zone::Deep)
                    spray(c, d, x, f.y, d.range(6, 24), a.rock, a.fern);
                if (!d.range(0, 5))
                    lily(c, x, f.y, d.range(1, 3), a.fern, r.zone == Zone::Reed ? 0xf48b6a : a.lit);
            }
            c.glow(f.x + f.w / 2, f.y - 1, f.w / 2, a.fern, 31, 24);
        }
    c.speck(0, 0, W, Water, 3, d);
    vignette(c, 43);
}
void Renderer::staticTitle(Canvas& c) {
    Dice d{83942};
    c.grad(0, 0, W, 208, 0x061223, 0x246868);
    c.glow(353, 103, 166, 0x31b2b2, 133, 164);
    c.glow(371, 137, 118, 0x589b89, 87);
    for (int i = 0; i < 216; i++) {
        int x = d.range(133, W), y = d.range(0, 205);
        c.dot(x, y, 0xb7f9de, d.range(26, 112));
    }
    for (int j : {172, 204, 222, 282, 335, 369, 391, 436}) {
        beam(c, j, -5, -69, 218, d.range(4, 29), 0x46bdb1, d.range(19, 49));
    }
    c.oval(336, 107, 96, 96, 0x5aded5, 31);
    c.ring(336, 107, 96, 96, 0xafeee0, 69);
    c.ring(336, 107, 92, 92, 0x87efdc, 39);
    clouds(c, d, 80, 186, 0x084457, 92);
    city(c, d, 198, 2, 0x103c49, 0x1b5154, false);
    wiretower(c, 247, 190, 79, 0x0c2934, 0xe26a48);
    wiretower(c, 441, 190, 109, 0x0c2c33, 0xc96239);
    c.curve(231, 121, 290, 201, 440, 91, 0x0a2735, 166);
    c.curve(250, 119, 380, 198, 440, 91, 0x0a2735, 166);
    clouds(c, d, 151, 201, 0x208589, 53);
    city(c, d, 206, 1, 0x0b202d, 0x10323a, true);
    c.glow(359, 185, 118, 0x25b1a2, 70, 51);
    for (int i = 0; i < 43; i++) {
        int u = d.range(178, 503);
        c.h(u, d.range(183, 206), d.range(2, 48), 0x165060);
    }
    c.grad(0, 204, W, 70, 0x0b414d, 0x061521);
    for (int j = 0; j < 22; j++) {
        int x = d.range(135, 307), h = d.range(39, 141);
        c.oval(x - d.range(0, 161), 0, d.range(11, 57), h / 4, 0x091623);
    }
    c.poly({{0, 0}, {281, 0}, {243, 15}, {227, 42}, {187, 61}, {174, 176}, {163, 208}, {0, 223}}, 0x05101c);
    for (int i = 0; i < 50; i++) {
        int x = d.range(131, 244), y = d.range(-35, 43);
        c.oval(x, y, d.range(6, 27), d.range(5, 28), 0x05101c);
        c.v(x, y, d.range(32, 105), 0x06131f);
    }
    for (int i = 0; i < 14; i++) {
        int x = d.range(155, 262);
        spray(c, d, x, 14, d.range(36, 113), 0x06101a, 0x143541, 1);
        c.curve(x, 0, x - 21, 80, x + 7, d.range(84, 181), 0x081520, 221, 2);
    }
    for (int i = 0; i < 8; i++) {
        int x = d.range(419, 499);
        c.oval(x, 0, 26, d.range(19, 50), 0x061724);
        spray(c, d, x, 11, d.range(30, 108), 0x051525, 0x153d44, 1);
    }
    c.chain(451, -11, 463, 167, 4, 0x05111b, 0x1c4a4b);
    c.chain(252, -10, 225, 127, 2, 0x040f1a, 0x16474c);
    c.curve(219, -3, 308, 92, 455, -9, 0x0b2530, 184, 2);
    c.curve(235, -6, 301, 67, 428, -18, 0x0d2c32, 229, 2);
    for (int x = 0; x < 247; x++) {
        int alpha = clampi(247 - x, 0, 124) * 2;
        c.wash(x, 0, 1, H, 0x030814, alpha);
    }
    c.glow(101, 73, 145, 0x144943, 49, 90);
    c.speck(0, 0, W, H, 3, d);
    vignette(c, 41);
}

void Renderer::staticEnding(Canvas& c, int id) {
    Dice d{2437};
    if (id == 3) {
        c.grad(0, 0, W, H, 0x15111c, 0x70452f);
        c.glow(227, 105, 191, 0xe39851, 138);
        for (int x = 0; x < W; x += 61) {
            c.v(x, 0, H, 0x261b23);
            c.v(x + 1, 0, H, 0x52312c);
            for (int j = 0; j < 19; j++)
                c.v(x + d.range(1, 58), d.range(0, H), d.range(14, 110), 0x442529);
        }
        c.rect(87, 33, 307, 125, 0x23171c);
        c.rect(85, 29, 307, 125, 0xb28a65);
        c.rect(90, 33, 297, 116, 0xc9a578);
        for (int i = 0; i < 4; i++)
            c.h(115, 49 + i * 7, d.range(94, 154), 0x86634d);
        if (backLanguage == Language::English)
            c.text(215, 80, L"To my daughter, Qiao He", 0x502c29, 16, Align::Center, 1);
        else
            c.text(244, 80, L"寄给我女儿　乔禾", 0x502c29, 18, Align::Center, 2);
        c.ring(335, 69, 20, 20, 0x9e4936);
        c.ring(335, 69, 17, 17, 0x9e4936);
        if (backLanguage == Language::English)
            c.micro(335, 66, "WT", 0x9e4936, Align::Center, 2);
        else
            c.text(335, 63, L"雾汀", 0x9e4936, 12, Align::Center);
        c.line(151, 121, 170, 105, 0x5d382a);
        c.line(170, 105, 191, 121, 0x5d382a);
        c.box(156, 121, 29, 18, 0x5d382a);
        c.box(171, 129, 7, 10, 0x5d382a);
        for (int x : {212, 219, 226})
            c.oval(x, 135, 1, 2, 0x483237);
    } else if (id == 0) {
        c.grad(0, 0, W, H, 0x130d20, 0x76232b);
        c.glow(240, 122, 159, 0xff5629, 118);
        city(c, d, 169, 2, 0x1a1223, 0x461a2a, true);
        for (int x : {31, 167, 333, 455}) {
            wiretower(c, x, 161, d.range(70, 126), 0x080b13, Red);
        }
        cables(c, d, 7, Black, 0x7c3638, 155);
        c.curve(48, 32, 221, 136, 455, 41, Black, 255, 2);
        c.rect(0, 163, W, H - 163, 0x090913);
    } else if (id == 1) {
        c.grad(0, 0, W, H, 0x0d1425, 0x123f46);
        for (int i = 0; i < 6; i++)
            arch(c, 40 + i * 80, 177, 64, 90, 0x19404b, 0x0b1826, true);
        c.glow(230, 106, 137, 0x4d947e, 99);
        cables(c, d, 19, Black, Teal, 90);
        iron(c, 188, 35, 104, 138, 0x0d1f2b, 0x346567);
        iron(c, 193, 40, 94, 128, 0x102a34, 0x2b4350);
        c.oval(240, 80, 27, 27, 0x030b16);
        c.ring(240, 80, 26, 26, 0x994e36);
        c.ring(240, 80, 23, 23, 0x38535e);
        c.h(218, 80, 44, 0x33526a);
        c.v(240, 58, 44, 0x33526a);
        c.oval(276, 114, 4, 4, 0x755038);
        c.h(263, 112, 14, 0xd08345);
        c.rect(0, 160, W, 110, 0x050b16);
        for (int i = 0; i < 4; i++)
            c.h(0, 160 + i * 3, W, 0x1e3340);
        c.chain(172, 0, 172, 97, 2, Black, 0x285455);
        lamp(c, 172, 97, Gold);
        diver(c, 219, 160, 1, 0, 0, 0, false, false);
    } else {
        c.grad(0, 0, W, 160, 0x432e53, 0xfca26b);
        c.glow(241, 135, 128, 0xffb052, 91, 134);
        c.oval(241, 130, 40, 40, 0xffdf9b);
        clouds(c, d, 42, 124, 0x805064, 90);
        city(c, d, 161, 1, 0x54394a, 0x8e5460, false);
        c.grad(0, 161, W, 109, 0x913e42, 0x1a1727);
        for (int x : {78, 387})
            wiretower(c, x, 163, 81, 0x271f30, Gold);
    }
    c.speck(0, 0, W, H, 3, d);
    vignette(c, 60);
}
void Renderer::water(int y, float time, Ink color, Ink foam, float ripple) {
    Canvas& c = image;
    if (y <= 0 || y >= H)
        return;
    for (int j = y + 1; j < H; j++) {
        int z = j - y;
        int off = ir(ripple * (1 + z * .073f) *
                     (2.1f * std::sin(time * 2.41f + z * .53f) + 1.7f * std::sin(time * 3.2f + z * 1.73f)));
        int source = clampi(y - z + int(mix(z * 51) % 5) - 3, 0, y - 1);
        int opacity = clampi(89 + z * 3, 85, 214);
        const Ink* src = c.row(source);
        Ink* dst = c.row(j);
        for (int x = 0; x < W; x++) {
            int u = clampi(x + off + int(mix((x >> 5) + z * 87) % 3) - 1, 0, W - 1);
            dst[x] = tint(src[u], color, opacity + dither(x, j));
        }
        if (z % 3 == 0)
            c.wash(0, j, W, 1, color, 43);
    }
    c.h(0, y, W, scale(foam, 145));
    for (int i = 0; i < 167; i++) {
        auto q = mix(547 + i * 513);
        int z = int(q % unsigned(H - y)), len = 2 + int((q >> 12) % 17);
        int x = (int((q >> 6) % 512) + ir(6 * std::sin(time * 1.3f + i))) % 512;
        int alpha = ir((.61f + .36f * std::sin(time * 2 + i)) * (z < 4 ? 193 : 70));
        c.wash(x, y + z, len, 1, foam, alpha);
    }
}
void Renderer::background(const Game& g) {
    int key = g.mode == Mode::Ending ? 101 + g.ending : g.isPlayView() ? g.room().id : 100;
    if (key != backKey || backSeed != g.world.seed || backLanguage != g.language) {
        backLanguage = g.language;
        backKey = key;
        backSeed = g.world.seed;
        if (key == 100)
            staticTitle(cache);
        else if (key >= 101)
            staticEnding(cache, g.ending);
        else {
            const Room& r = g.room();
            staticRoom(cache, r);
            Dice d{uint32_t(234 + g.room().id)};
            for (auto& f : r.floors)
                if (f.kind == Kind::Land)
                    art::pier(cache, d, f.x, f.y, f.w, palette(r.zone), r.zone);
        }
    }
    image = cache;
}
void Renderer::title(const Game& g, bool plain) {
    auto& c = image;
    float t = g.uiTime;
    for (int i = 0; i < 11; i++) {
        int x = 472 - int(std::fmod(51.f * i + t * (5 + i % 4), 297.f));
        int y = 46 + (i * 37) % 139 + ir(3 * std::sin(i + t));
        fish(c, x, y, -1, 1 + i % 3, 0x092c37, 0x65af94, t);
    }
    colossus(c, 336 + ir(2 * std::sin(t * .66f)), 148 + ir(2 * std::sin(t * .97f)), t, true, true);
    for (int i = 0; i < 260; i++) {
        uint32_t seed = mix(421 + i * 392);
        int x = 158 + int(seed % 332) + ir(3 * std::sin(t * .5f + i * .51f));
        int y = 205 - int(std::fmod(float((seed >> 10) % 206) + t * (4 + i % 8), 206.f));
        if ((i % 13) == 0)
            c.ring(x, y, 1, 1, 0x92d7bc, 104);
        else
            c.dot(x, y, (i % 7 == 0) ? Gold : 0xabffed, int((1.21f + std::sin(t * 1.3f + i * 3.24f)) * 60));
    }
    for (int i = 0; i < 36; i++) {
        int x = 183 + (i * 137) % 296, y = (int(t * 74 + i * 31) % 201);
        c.line(x, y, x - 1, y + 9, 0x81bfad, 49);
    }
    water(205, t, 0x061724, 0x3a8e8c, 1.3f);
    c.glow(330, 211, 91, 0x2d978e, 62, 32);
    c.glow(334, 244, 50, 0xff6335, 60, 19);
    // Near silhouettes, camera-side of the water plane.
    Dice d{4159};
    c.poly({{0, 185}, {132, 181}, {168, 198}, {234, 207}, {259, 226}, {284, 239}, {308, 270}, {0, 270}}, 0x040914);
    c.poly({{480, 157},
            {449, 178},
            {413, 189},
            {388, 202},
            {384, 208},
            {367, 219},
            {357, 253},
            {327, 270},
            {480, 270}},
           0x040a14);
    for (int i = 0; i < 40; i++) {
        int x = d.range(382, 479), y = ir(213 - (x - 384) * .31f) + d.range(-7, 7);
        c.oval(x, y, d.range(5, 13), d.range(4, 8), 0x050a12);
        spray(c, d, x, y, d.range(5, 20), 0x081922, 0x17353a);
    }
    c.rect(346, 213, 83, 7, 0x040a13);
    c.h(344, 212, 74, 0x38807a);
    c.h(350, 214, 15, 0x8c623c);
    c.v(352, 213, 23, Black);
    c.rect(373, 214, 5, 43, Black);
    c.line(353, 216, 375, 236, Black);
    c.line(354, 216, 376, 236, Black);
    c.glow(357, 195, 28, Gold, 41);
    diver(c, 362, 212, -1, t, 0, 0, false, false);
    c.rect(430, 123, 5, 83, Black);
    c.h(420, 127, 25, Black);
    c.h(419, 128, 26, 0x15212b);
    c.curve(432, 128, 459, 153, 482, 101, Black, 224, 2);
    c.curve(432, 133, 466, 146, 480, 134, Black, 224);
    c.v(423, 128, 21, Black);
    lamp(c, 423, 149, 0xff9046);
    for (int i = 0; i < 43; i++) {
        int x = d.range(153, 263), y = 170 + (x - 149) / 2 + d.range(0, 31);
        spray(c, d, x, y, d.range(11, 42), 0x050911, 0x10272e);
    }
    for (int i = 0; i < 8; i++)
        lily(c, 401 + i * 8, 200 - i * 2, 2, 0x4c3133, 0xc13d32);
    lily(c, 254, 232, 4, 0x462532, 0xb42b29);
    c.wash(0, 232, W, 38, Black, 55);
    for (int j = 0; j < 12; j++)
        c.wash(0, 238 + 3 * j, W, 3, 0x040814, 9 + j * 14);
    if (!plain)
        titleLogo(g);
}
void Renderer::ending(const Game& g) {
    auto& c = image;
    float t = g.uiTime;
    if (g.ending == 3) {
        for (int i = 0; i < 7; i++)
            c.dot(183 + ir(3 * std::sin(t + i)), 118 - int(std::fmod(t * 6 + i * 3, 17.f)), 0x53392c, 148);
    } else if (g.ending == 1) {
        c.glow(240, 80, 34, Blood, ir(41 + 22 * std::sin(t * 1.2f)));
        c.oval(236 + ir(6 * std::sin(t)), 78, 2, 2, 0x9c4741);
    } else {
        if (g.ending == 0) {
            c.glow(240, 108, 50, 0xc72519, 135);
            c.oval(240, 105, 27, 11, 0x4b0d1c);
            c.oval(240, 105, 22, 6, 0xf6532d);
            c.oval(240 + ir(3 * std::sin(t)), 105, 4, 9, 0x120a19);
        }
        water(160, t, g.ending == 0 ? 0x1c101d : 0x2c1f29, g.ending == 0 ? 0x762833 : 0xef9264);
        if (g.ending == 2) {
            int v = 157 + ir(2 * std::sin(t * 2));
            c.poly({{179, v}, {297, v}, {272, v + 12}, {204, v + 12}}, Black);
            c.rect(202, v - 17, 43, 17, 0x150f1a);
            c.h(197, v - 18, 53, 0x291c1f);
            c.v(215, v - 48, 33, Black);
            c.line(215, v - 45, 265, v, Black);
            c.rect(208, v - 13, 10, 9, Gold);
            c.rect(224, v - 13, 11, 9, Gold);
            c.oval(264, v - 17, 4, 5, Black);
            c.rect(260, v - 13, 8, 14, Black);
            c.h(260, v - 14, 9, Red);
            c.oval(276, v - 12, 3, 4, Black);
            c.rect(273, v - 9, 6, 9, Black);
        }
    }
    c.rect(0, 0, W, 23, Black);
    for (int i = 0; i < 33; i++)
        c.wash(0, 157 + i, W, 1, Black, 8 * i);
    c.rect(0, 190, W, H - 190, Black);
}
void Renderer::ambient(const Game& g) {
    auto& c = image;
    const auto& r = g.room();
    const auto& a = palette(r.zone);
    float t = g.playTime;
    if (r.zone == Zone::Shore && r.id < 2) {
        for (int i = 0; i < 123; i++) {
            int y = int(std::fmod(i * 59 + t * (89 + i % 6 * 10), float(Water)));
            int x = (i * 197 + 317 - y / 5) % W;
            c.line(x, y, x - 2, y + 8, 0x92c8df, i % 4 ? 49 : 88);
        }
        for (int i = 0; i < 9; i++) {
            float s = std::fmod(t * 2.8f + i * .41f, 1.f);
            c.ring(13 + i * 57, Ground, ir(s * 5) + 1, 1, 0x8fc7c2, ir(170 * (1 - s)));
        }
    }
    if (r.zone == Zone::Reed || r.zone == Zone::Deep) {
        for (int j = 0; j < 8; j++) {
            int u = int(std::fmod(j * 71 + t * 11, 523.f)) - 23;
            int v = 55 + (j * 113 + r.id * 6) % 131 + ir(std::sin(t * 1.38f + j) * 6);
            fish(c, u, v, 1, 1 + j % 3, a.rock, a.fern, t);
        }
    }
    if (r.zone == Zone::Kiln) {
        for (int j : {64, 413})
            gears(c, j, 80 + ir(24 * std::cos(float(r.id))), 25, 0x1a101b, 0x683328,
                  j == 64 ? t * .31f : -t * .31f);
    }
    for (int i = 0; i < 101; i++) {
        auto k = mix(i * 137 + 21 + r.id);
        int x = int(k % 469) + ir(std::sin(t * .74f + i) * 7);
        int y =
            240 - int(std::fmod((k >> 10) % 237 + (i % 5 + 3) * t * (r.zone == Zone::Kiln ? 3.2f : 1.f), 237.f));
        int q = ir(60 + 50 * std::sin(t * 2.15f + i * 43));
        if (i % 13 == 0) {
            c.glow(x, y, 6, a.lamp, q);
            c.dot(x, y, a.lamp, q + 80);
        } else
            c.dot(x, y, r.zone == Zone::Kiln ? a.lamp : a.lit, q + 19);
    }
    if (r.zone == Zone::Mail) {
        for (int j = 0; j < 17; j++) {
            float s = t * (9 + j % 8) + j * 29;
            int x = 19 + (j * 141) % 439 + ir(7 * std::sin(s * .12f)), y = int(std::fmod(s, 239.f));
            int w = ir(2 * std::sin(t * 2 + j));
            c.line(x - 2, y - w, x + 2, y + w, 0xffe4b6, 157);
            c.line(x - 2, y + 1 - w, x + 2, y + 1 + w, 0xffe4b6, 84);
        }
    }
    if (r.id == 2) {
        for (int j = 0; j < 3; j++) {
            int x = 210 + 30 * j;
            bool on = g.has(uint32_t(West) << j);
            c.v(x, 61, 11, Black);
            bell(c, x, 89, 15, on ? Gold : 0x59757e, on);
            if (on)
                c.glow(x, 84, 21, Gold, 90);
        }
    }
}
void Renderer::foreground(const Game& g) {
    auto& c = image;
    const auto& r = g.room();
    auto& a = palette(r.zone);
    water(Water, g.playTime, a.deep, a.fern);
    for (int x = 0; x < W; x += 7) {
        int w = 4 + int(mix(x) % 8);
        c.rect(x, H - w / 2, w, w, a.dark);
    }
    if (g.run().hp == 1 && g.mode == Mode::Playing) {
        float pulse = .48f + .35f * std::sin(g.playTime * 8);
        for (int i = 0; i < 17; i++) {
            int amount = ir((17 - i) * 4 * pulse);
            c.wash(i, i, 1, H - 2 * i, Red, amount);
            c.wash(W - i - 1, i, 1, H - 2 * i, Red, amount);
            c.wash(i, i, W - 2 * i, 1, Red, amount);
            c.wash(i, H - i - 1, W - 2 * i, 1, Red, amount);
        }
    }
    if (g.flash > 0 && g.options().shake)
        c.wash(0, 0, W, H, g.p.invul > .8f ? Blood : Pearl, ir(531 * g.flash));
    int bright = g.options().brightness;
    if (bright != 2) {
        if (bright < 2)
            c.wash(0, 0, W, H, 0x020812, (2 - bright) * 36);
        else
            for (auto& col : c.pix)
                col = shift(scale(col, 256 + 24 * (bright - 2)), (bright - 2) * 6);
    }
}
void Renderer::stage(const Game& g) {
    auto& c = image;
    const auto& r = g.room();
    ambient(g);
    apparition(c, g);
    beast(c, g);
    for (int i = 0; i < 4; i++)
        door(c, g, r.exits[i], i);
    for (auto& b : r.floors)
        block(c, g, b);
    for (auto& v : r.items)
        object(c, g, v);
    if (r.pairs.n)
        relay(c, g);
    for (int i = 0; i < r.knots.n; i++)
        knot(c, g, r.knots[i], i);
    for (auto& v : r.traps)
        trap(c, g, v);
    attacks(c, g);
    sparks(c, g);
    actor(c, g);
    foreground(g);
    if (g.shake > .6f && g.options().shake && g.mode == Mode::Playing) {
        int ox = ir(std::sin(g.playTime * 173.f) * g.shake * .75f);
        int oy = ir(std::cos(g.playTime * 113.f) * g.shake * .61f);
        if (ox || oy) {
            for (int j = 0; j < H; j++) {
                int y = oy < 0 ? H - 1 - j : j;
                int source = clampi(y + oy, 0, H - 1);
                std::memmove(c.row(y) + std::max(-ox, 0), c.row(source) + std::max(ox, 0),
                             (W - std::abs(ox)) * sizeof(Ink));
            }
        }
    }
}
void Renderer::draw(const Game& g) {
    background(g);
    if (g.isPlayView()) {
        stage(g);
        if (g.mode == Mode::Playing) {
            hud(g);
            if (g.travel > .13f)
                image.wash(0, 0, W, H, Black, ir((g.travel - .13f) * 1111));
        }
    } else if (g.mode == Mode::Ending)
        ending(g);
    else
        title(g, g.mode != Mode::Title);
    overlays(g);
}
} // namespace tide
