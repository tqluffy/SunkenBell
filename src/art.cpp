#include "paint.hpp"
#include <cmath>

namespace tide::art {
void spray(Canvas& c, Dice& d, int x, int y, int height, Ink a, Ink b, int dir) {
    int drift = d.range(-7, 7);
    c.line(x, y, x + drift, y + height * dir, a);
    for (int i = 0; i < height; i += d.range(2, 4)) {
        int u = x + drift * i / height, v = y + i * dir;
        int size = std::max(1, (height - i) * 4 / height);
        for (int sign : {-1, 1})
            if (d.range(0, 6)) {
                int off = d.range(1, size + 1);
                c.line(u, v, u + off * sign, v + dir * (off + 1), a);
                c.dot(u + off * sign, v + dir * (off + 1), b);
                if (off >= 3)
                    c.line(u + sign, v, u + off * sign, v + dir * off, b, 103);
            }
    }
}
void lily(Canvas& c, int x, int y, int n, Ink stem, Ink floret) {
    Dice d{mix(unsigned(x + 109 * y))};
    for (int i = 0; i < n; i++) {
        int h = d.range(7, 17), dx = d.range(-6, 6);
        int u = x + dx, v = y - h;
        c.line(x, y, u, v, stem);
        for (int j = -2; j <= 2; j++) {
            c.line(u, v, u + j * 2, v + d.range(-3, 0), scale(floret, d.range(101, 218)));
            c.dot(u + j * 2, v - 1 - d.range(0, 3), floret);
        }
        c.h(u - 1, v, 3, floret);
        c.dot(u, v - 2, Gold);
        c.line(x, y, x - dx, y - 5, scale(stem, 157));
    }
}
void cobble(Canvas& c, Dice& d, int x, int y, int w, int height, Ink a, Ink b) {
    c.rect(x, y, w, height, scale(a, 148));
    for (int v = 0; v < height; v += 8) {
        for (int u = 0; u < w;) {
            int len = std::min(d.range(8, 18), w - u);
            Ink col = tint(a, b, d.range(0, 52));
            if (len > 1) {
                int h = std::min(7, height - v);
                c.rect(x + u, y + v, len - 1, h, col);
                c.h(x + u + 1, y + v, len - 3, tint(col, b, 78));
                if (h > 3)
                    c.dot(x + u + 1, y + v + 1, b, 60);
                if (h > 6) {
                    c.h(x + u + len / 2, y + v + 6, len / 2, scale(col, 168));
                    for (int j = 0; j < 5; j++)
                        c.dot(x + u + d.range(1, len - 1), y + v + d.range(1, 6), b, d.range(15, 56));
                }
            }
            u += len;
        }
    }
}
void pier(Canvas& c, Dice& d, int x, int y, int w, const Palette& p, Zone z) {
    bool metal = z == Zone::Kiln || z == Zone::Tower;
    c.rect(x, y, w, H - y, p.dark);
    if (z == Zone::Shore) {
        for (int i = x + 7; i < x + w; i += 29) {
            c.rect(i - 2, y + 6, 8, H - y, p.rock);
            c.v(i + 4, y + 6, H - y, scale(p.rim, 136));
            c.line(i - 2, y + 8, std::min(x + w - 1, i + 25), y + 29, p.rock);
            c.line(i - 2, y + 11, std::min(x + w - 1, i + 25), y + 32, p.rock);
            c.rect(i - 3, y + 11, 10, 3, p.dark);
            c.h(i - 2, y + 11, 8, p.rim);
        }
    } else {
        cobble(c, d, x, y + 3, w, 30, p.dark, scale(p.rim, 140));
        for (int i = x + 3; i < x + w - 10; i += d.range(31, 55)) {
            c.rect(i, y + 6, 6, 34, p.rock);
            c.v(i, y + 6, 18, p.rim);
            c.h(i - 1, y + 11, 10, p.dark);
            c.dot(i + 2, y + 9, p.fern);
        }
    }
    c.rect(x, y, w, 9, p.rock);
    c.h(x, y + 7, w, p.dark);
    c.h(x, y + 8, w, scale(p.rim, 141));
    for (int i = x; i < x + w;) {
        int len = std::min(x + w - i, d.range(9, 21));
        Ink color = tint(p.rock, p.rim, d.range(45, 150));
        c.rect(i, y + 1, len - 1, 5, color);
        c.h(i + 1, y + 5, len - 2, scale(color, 151));
        c.h(i, y + 1, len - 1, p.rim);
        c.dot(i + 1, y + 3, p.fern);
        if (metal)
            c.dot(i + len - 2, y + 3, p.fern);
        if (len > 5)
            c.h(i + 2, y + 3, d.range(2, len - 3), p.dark);
        i += len;
    }
    c.h(x, y, w, p.lit);
    c.h(x, y + 1, w, p.fern);
    for (int i = x; i < x + w - 3; i++) {
        int j = d.range(0, 18);
        if (!j)
            c.h(i, y, d.range(1, 4), p.fern);
        if (z == Zone::Reed || z == Zone::Deep || z == Zone::Shore) {
            if (j < 7)
                c.v(i, y + 1, d.range(2, 9), j < 4 ? p.fern : p.rim);
            if (!j)
                spray(c, d, i, y + 4, d.range(6, 27), p.rim, p.fern, 1);
            if (j == 2)
                c.line(i, y - 1, i + d.range(-2, 2), y - d.range(2, 6), p.fern);
        }
    }
    c.v(x, y, 10, p.rim);
    c.v(x + w - 1, y, 10, p.rim);
    c.dot(x + 1, y, p.lit);
    c.dot(x + w - 2, y, p.lit);
    if (metal)
        for (int a : {x + 4, x + w - 12}) {
            c.rect(a, y + 1, 8, 5, p.rock);
            for (int n = 0; n < 2; n++)
                c.line(a + n * 4, y + 4, a + n * 4 + 3, y + 1, p.lit);
        }
}
void gears(Canvas& c, int x, int y, int r, Ink a, Ink b, float angle) {
    if (r < 3)
        return;
    int teeth = std::max(8, r / 2);
    for (int i = 0; i < teeth; i++) {
        float w = Tau * i / teeth + angle;
        int px = x + ir(r * std::cos(w)), py = y + ir(r * std::sin(w));
        int z = std::max(1, r / 12);
        c.rect(px - z, py - z, z * 2 + 1, z * 2 + 1, a);
        if ((i % 2) == 0) {
            c.line(x, y, px, py, a);
            c.line(x + 1, y, px + 1, py, a);
        }
    }
    for (int i = 0; i < std::max(2, r / 5); i++)
        c.ring(x, y, r - i, r - i, a);
    c.ring(x, y, r - 1, r - 1, b, 120);
    c.ring(x, y, r * 3 / 4, r * 3 / 4, b, 92);
    c.oval(x, y, r / 4, r / 4, a);
    c.ring(x, y, r / 6, r / 6, b);
}
void city(Canvas& c, Dice& d, int y, int size, Ink a, Ink b, bool windows) {
    for (int i = -16; i < W + 16;) {
        int w = d.range(11, 28) * size, v = y - d.range(5, 35) * size;
        Ink shade = tint(a, b, d.range(0, 74));
        c.rect(i, v, w, y - v + 3, shade);
        int t = d.range(0, 6);
        if (t <= 3) {
            c.poly({{i - 5, v + 1}, {i + w / 2, v - 9 * size}, {i + w + 6, v + 1}}, shade);
            c.h(i - 5, v, w + 10, a);
            c.line(i - 4, v, i - 7, v - 3, a);
            c.line(i + w + 5, v, i + w + 8, v - 3, a);
            c.rect(i + w / 2 - 2, v - 11 * size, 4, 4 * size, a);
        }
        if (t == 5) {
            c.rect(i + w / 2 - 4, v - 17 * size, 9, 17 * size, a);
            c.poly({{i + w / 2 - 7, v - 14 * size}, {i + w / 2, v - 29 * size}, {i + w / 2 + 7, v - 14 * size}},
                   a);
            c.v(i + w / 2, v - 34 * size, 12 * size, a);
        }
        if (t >= 4)
            c.rect(i + 5, v - d.range(6, 17), 3, 18, shade);
        if (windows)
            for (int u = i + 3; u < i + w - 2; u += size * 4)
                for (int j = v + 4; j < y - 2; j += 7 * size) {
                    if (!d.range(0, 9))
                        c.rect(u, j, size, 2 * size, tint(b, Gold, d.range(20, 137)));
                    else
                        c.rect(u, j, size, 2 * size, a);
                }
        i += w + d.range(-3, 3);
    }
}
void lamp(Canvas& c, int x, int y, Ink hue, bool on) {
    c.rect(x - 3, y - 4, 7, 9, Black);
    c.h(x - 4, y - 4, 9, 0x574138);
    c.h(x - 3, y - 5, 7, 0xb17b46);
    c.h(x - 4, y + 4, 9, 0x392433);
    c.rect(x - 2, y - 3, 5, 7, on ? scale(hue, 160) : 0x28363a);
    if (on) {
        c.rect(x - 1, y - 2, 3, 5, hue);
        c.v(x, y - 2, 4, Pearl);
        c.glow(x, y, 17, hue, 111);
        c.glow(x, y, 37, hue, 30);
    }
    c.h(x - 3, y + 3, 7, 0x643521);
}
void fish(Canvas& c, int x, int y, int d, int size, Ink shade, Ink eye, float t) {
    int w = size * 2, off = ir(std::sin(t * 6 + x * .071f) * size * .7f);
    c.oval(x, y, w, size, shade);
    c.poly({{x - d * size, y}, {x - d * (w + size), y - size + off}, {x - d * (w + size), y + size + off}}, shade);
    c.dot(x + d * size, y, eye);
}
void bell(Canvas& c, int x, int bottom, int size, Ink metal, bool active, bool eye) {
    const int hw = size * 2 / 3, top = bottom - size;
    Ink edge = active ? metal : scale(metal, 146), a = scale(edge, 100), b = scale(edge, 54);
    c.ring(x, top - 1, std::max(1, hw / 4), std::max(1, size / 5), a);
    c.oval(x, top + size / 3, hw * 3 / 4, size / 3, b);
    for (int v = 1; v < size; v++) {
        float z = v / float(size);
        int width = ir(hw * (.65f + .33f * z * z * z) * std::min(1.f, .36f + z * 3.9f));
        c.h(x - width, top + v, width * 2 + 1, b);
        c.h(x - width + 1, top + v, width * 2 / 3, a);
        c.dot(x - width, top + v, edge);
        c.dot(x + width - 1, top + v, a);
        if (v == size / 3 || v == size - 4)
            c.h(x - width, top + v, width * 2 + 1, a);
    }
    c.oval(x, bottom, hw, std::max(1, size / 6), Black);
    c.ring(x, bottom, hw, std::max(1, size / 6), edge);
    c.oval(x, bottom + size / 7, std::max(1, size / 7), std::max(1, size / 7), a);
    c.h(x - hw / 3, top + 1, hw * 2 / 3, edge);
    if (eye) {
        int v = top + size / 2;
        c.oval(x, v, size / 4, size / 5, Black);
        c.ring(x, v, size / 4 + 1, size / 5 + 1, a);
        c.oval(x, v, size / 7, size / 9, active ? Ice : Gold);
        c.v(x, v - size / 10, size / 5 + 1, Black);
    }
    if (active)
        c.glow(x, bottom - 2, size, metal, 65);
}

// The hanging bronze bell. A flared silhouette, embossed relief, a split
// rim and a biological eye share a centre line but are drawn independently.
void colossus(Canvas& c, int x, int y, float t, bool live, bool large) {
    float k = large ? 1.f : .77f;
    const int size = ir(116 * k), half = ir(61 * k);
    const Ink voids = 0x040a12, base = 0x142429, deep = 0x0c161b, copper = 0x95603d, verd = 0x245153,
              gem = 0x58a89a, glint = 0xe6ac61, skin = 0x6e2b26;
    Dice d{272822};
    const int yy = y - size;
    for (int s : {-1, 1}) {
        c.chain(x + ir(33 * k * s), yy + 36, x + ir(91 * k * s), -9, ir(2 * k), voids, verd);
        c.chain(x + ir(17 * k * s), yy + 11, x + ir(14 * k * s), -11, 3, base, gem);
        c.ring(x + ir(23 * k * s), yy + 16, ir(9 * k), ir(17 * k), base);
        c.ring(x + ir(23 * k * s), yy + 16, ir(8 * k), ir(16 * k), verd);
        c.ring(x + ir(23 * k * s), yy + 16, ir(10 * k), ir(18 * k), copper, 125);
    }
    c.oval(x, yy + 9, ir(15 * k), ir(16 * k), voids);
    c.oval(x, yy + 6, ir(10 * k), ir(12 * k), verd);
    c.oval(x, yy + 6, ir(7 * k), ir(9 * k), voids);
    c.chain(x, yy + 10, x, -14, 4, base, copper);
    c.oval(x, yy + 20, ir(28 * k), ir(7 * k), verd);
    c.oval(x, yy + 23, ir(31 * k), ir(7 * k), base);
    c.oval(x, yy + 22, ir(26 * k), ir(5 * k), voids);
    for (int i = 0; i < 8; i++)
        c.rect(x - 22 + 6 * i, yy + 13 + d.range(-2, 2), 4, 15, base);
    int left[128]{}, right[128]{};
    for (int i = 0; i <= size; i++) {
        float z = float(i) / size;
        int width = ir(half * (.5f + .17f * std::min(z * 2.6f, 1.f) + .32f * std::pow(z, 6.f)));
        if (z < .13f)
            width = ir(width * (.49f + .51f * std::sqrt(z / .13f)));
        if (std::abs(i - ir(size * .23f)) < 2 || std::abs(i - size + 10) < 2 || std::abs(i - size + 3) < 3)
            width += 3;
        int v = yy + 20 + ir(i * .83f);
        left[i] = x - width;
        right[i] = x + width;
        for (int j = -width; j <= width; j++) {
            float q = float(j) / width;
            int py = v + ir(5 * k * q * q);
            float p = std::abs(q);
            int grain = d.range(-6, 5);
            Ink paint = tint(voids, base, ir(66 + 104 * (1 - p)));
            if (q < -.10f)
                paint = tint(paint, verd, ir(160 * (-q)));
            if (q > .4f)
                paint = tint(paint, deep, 151);
            if ((i / (int(7 * k) + 1) + j / 5) % 7 == 0)
                paint = tint(paint, verd, 28);
            if (p > .87f)
                paint = tint(paint, gem, ir(112 * (p - .87f) / .13f));
            if (j == -width || j == width)
                paint = tint(paint, gem, d.range(103, 244));
            if (i == 0 || i == 3 || i == ir(size * .18f) || i == ir(size * .23f) || i == size - 12 ||
                i == size - 4 || i == size)
                paint = tint(q < -.1f ? copper : verd, glint, d.range(11, 102));
            if (i == size - 8 || i == size - 10 || i == ir(size * .26f))
                paint = voids;
            if (((j * 23 / width + 23) % 7 == 0 || (j * 23 / width + 24) % 7 == 0) && i > size * .25f &&
                i < size - 12)
                paint = tint(paint, (j * 23 / width + 23) % 7 == 0 ? voids : verd, 99);
            c.dot(x + j, py, shift(paint, grain));
        }
    }
    for (int u = -4; u <= 4; u++) {
        int px = x + ir(u * 8 * k), py = yy + ir(39 * k) + u * u / 6;
        c.oval(px, py, 2, 3, voids);
        c.v(px - 1, py - 2, 5, copper);
        c.dot(px - 1, py - 2, glint);
    }
    for (int sign : {-1, 1}) {
        for (int j = 0; j < 5; j++) {
            int u = x + sign * ir((21 + 4 * j) * k), v = yy + ir((48 + j * 2) * k);
            c.curve(u, v, u + sign * 4, v + 19, u + sign * 3, v + ir(34 * k), j % 2 ? deep : verd, 123, 1);
        }
        for (int h = 0; h < 3; h++) {
            int v = y - ir((15 + h * 4) * k);
            c.curve(x, v, x + sign * ir(23 * k), v - 1, x + sign * ir(46 * k), v + 5, h == 0 ? copper : verd, 162);
        }
        for (int j = 0; j < 5; j++) {
            int u = x + sign * ir((10 + 8 * j) * k), v = y - ir(17 * k) + j * j / 6;
            c.line(u - 3, v, u, v - 5, verd);
            c.line(u, v - 5, u + 3, v, copper);
            c.dot(u, v - 3, glint);
        }
        for (int i = 0; i < 7; i++) {
            int ii = d.range(26, size - 13), u = sign < 0 ? left[ii] : right[ii], v = yy + 20 + ir(ii * .83f) + 4;
            c.v(u, v, d.range(6, 27), base);
            c.dot(u, v, gem, 119);
            if (i % 3 == 0)
                spray(c, d, u, v, d.range(10, 28), voids, verd, 1);
        }
        int start = sign < 0 ? y - 24 : y - 43;
        int sx = x + ir(sign * 38 * k);
        c.line(sx, start, sx - sign * 7, start + 9, voids);
        c.line(sx - sign * 7, start + 9, sx - sign * 2, start + 16, voids);
        c.line(sx - sign * 2, start + 16, sx - sign * 9, start + 30, voids);
        c.line(sx - sign * 6, start + 10, sx - sign * 1, start + 16, copper, 81);
    }
    int baseY = y + 2;
    c.oval(x, baseY, half + 3, ir(9 * k), voids);
    c.ring(x, baseY, half + 3, ir(9 * k), verd);
    c.ring(x, baseY + 1, half + 2, ir(9 * k), copper, 156);
    c.oval(x, baseY, half - 5, ir(6 * k), 0x02040b);
    c.oval(x, baseY + 1, half - 13, ir(4 * k), 0x1d1118);
    for (int i = 0; i < 26; i++) {
        int u = x + d.range(-half + 5, half - 5), v = baseY + d.range(2, 6);
        int len = d.range(4, 31);
        c.curve(u, v, u + d.range(-5, 5), v + len - 7, u + ir(std::sin(t * 1.22f + i) * 5), v + len, voids, 229,
                i % 4 == 0 ? 2 : 1);
        c.dot(u, v + len + 4, gem, 117);
    }
    c.chain(x, baseY - 2, x, baseY + 17, 2, voids, copper);
    c.oval(x, baseY + 18, 6, 9, voids);
    c.ring(x, baseY + 18, 6, 9, copper);
    if (live)
        c.glow(x, baseY + 2, half + 7, 0xce351f, 105, 16);
    int cy = yy + ir(72 * k), rad = ir(23 * k);
    c.oval(x, cy, rad + 6, rad + 6, deep);
    c.ring(x, cy, rad + 6, rad + 6, verd);
    c.ring(x, cy - 1, rad + 4, rad + 4, copper);
    c.ring(x, cy, rad + 3, rad + 3, base);
    for (int i = 0; i < 28; i++) {
        float angle = Tau * i / 28;
        int u = x + ir((rad + 2) * std::cos(angle)), v = cy + ir((rad + 2) * std::sin(angle));
        c.rect(u - 1, v - 1, 3, 3, voids);
        c.dot(u - 1, v - 1, glint, 164);
        c.dot(u, v, copper);
    }
    c.oval(x, cy, rad, rad, voids);
    c.ring(x, cy, rad - 2, rad - 2, skin);
    float blink = clampf(std::abs(std::fmod(t + 1.8f, 6.3f) - 4.85f) * 5.f, 0, 1);
    if (live) {
        int eyeH = ir(k * (1 + blink * 9));
        for (int j = -rad + 2; j <= rad - 2; j++) {
            float q = float(j) / (rad - 2);
            int h = ir(eyeH * (1.f - q * q));
            c.v(x + j, cy - h, 2 * h + 1, tint(0x9d1d1e, 0xff9d63, ir(211.f * (1.f - std::abs(q)))));
            c.dot(x + j, cy + h + 1, 0xff5e35);
            c.dot(x + j, cy - h - 1, 0x7e201b);
            if (j % 4 == 0)
                c.dot(x + j, cy - h, Gold);
        }
        int pupil = x + ir(k * 4 * std::sin(t * .74f));
        c.oval(pupil, cy, ir(5 * k), eyeH + 1, 0x220911);
        c.oval(pupil, cy, ir(2 * k), eyeH, 0x010306);
        c.glow(x, cy, ir(68 * k), 0xea2614, 94, ir(45 * k));
        c.glow(x, cy, ir(49 * k), 0xff350a, 115, ir(19 * k));
        c.oval(pupil, cy, ir(2 * k), eyeH, 0x160910);
        if (eyeH > 2) {
            c.rect(pupil + 2, cy - 4, 3, 2, Pearl);
            c.dot(pupil - 3, cy + 2, 0xffae74);
        }
    } else
        c.curve(x - rad + 2, cy, x, cy + 6, x + rad - 2, cy, copper);
    for (int s : {-1, 1})
        for (int j = 0; j < 7; j++) {
            int v = cy + ir(15 * k) - j * 3, dx = ir(k * (11 + j * 2));
            c.line(x + dx * s, v, x + (dx + 4) * s, v + 4, copper, 130);
        }
}

void diver(Canvas& c, int x, int y, int dir, float t, float gait, int pose, bool hurt, bool boost) {
    // Boots stay at the collision plane. The cap, hose and scarf move on
    // separate cycles, so running, landing and a suspended jump read at 1x.
    int walk = pose == 1 ? ir(3 * std::sin(gait)) : 0;
    int bob = pose == 1 ? ir(std::abs(std::sin(gait)) * 1.2f) : pose == 4 ? 2 : int(std::sin(t * 2.7f) > .67f);
    int base = y + bob - (pose == 2 ? 1 : 0), push = boost ? 3 : pose == 1 ? 1 : 0;
    auto q = [&](int a, int b, int w, int h, Ink col) {
        c.rect(x + (dir == 1 ? a : -a - w + 1), base + b, w, h, hurt ? 0xffe3c5 : col);
    };
    auto p = [&](int a, int b, Ink col) { q(a, b, 1, 1, col); };
    Ink outline = 0x130e1c, shoe = 0x423441, cloth = 0x164654, cyan = 0x3a8080;
    Ink rust = 0x743636, redcoat = 0xda3b2b, orange = 0xff7242;
    Ink bronze = 0x885535, brass = 0xd89a4b, cream = 0xffde93;
    for (int sign : {-1, 1}) {
        int offset = walk * sign + sign * 2, raise = pose == 2   ? (sign > 0 ? 3 : 0)
                                                     : pose == 3 ? (sign < 0 ? 2 : 0)
                                                     : boost     ? 2
                                                                 : std::max(0, walk * sign / 2);
        c.rect(x + dir * offset - 2, y - 6 - raise, 4, 6, outline);
        c.rect(x + dir * offset - 1, y - 5 - raise, 2, 3, shoe);
        c.h(x + dir * offset - 2 + (dir > 0 ? 1 : -1), y - 2 - raise, 4, bronze);
        c.h(x + dir * offset - 2 + (dir > 0 ? 1 : -1), y - 1 - raise, 4, outline);
    }
    q(-5, -11, 10, 7, outline);
    q(-4, -10, 8, 5, cloth);
    q(-2, -9, 5, 3, cyan);
    q(-5, -6, 10, 1, bronze);
    q(0, -6, 2, 1, cream);
    q(-6, -12, 4, 7, outline);
    q(-6, -11, 2, 5, bronze);
    p(-6, -11, brass);
    q(-4, -9, 3, 3, rust);
    q(-4, -9, 2, 2, redcoat);
    int tail = boost ? 17 : pose == 1 ? 12 : 9;
    for (int i = 2; i <= tail; i++) {
        int b = -11 + ir(1.5f * std::sin(i * .62f - t * 8)) + ((pose == 0) ? i / 3 : 0);
        q(-i, b, 1, i == tail ? 1 : 2, i % 4 == 0 ? orange : redcoat);
        if (i < tail - 1)
            p(-i, b + 2, rust);
    }
    q(-5, -13, 11, 4, outline);
    q(-5, -12, 10, 2, redcoat);
    q(-4, -12, 7, 1, orange);
    int a = push;
    q(a - 5, -21, 10, 9, outline);
    q(a - 6, -19, 12, 5, outline);
    q(a - 4, -22, 8, 2, outline);
    q(a - 3, -23, 5, 1, outline);
    q(a - 4, -20, 9, 7, bronze);
    q(a - 5, -19, 11, 5, bronze);
    q(a - 3, -21, 7, 2, brass);
    q(a - 2, -22, 4, 1, brass);
    q(a - 4, -19, 8, 4, brass);
    q(a - 2, -21, 4, 1, cream);
    p(a - 4, -19, cream);
    p(a - 3, -20, cream);
    q(a - 1, -19, 7, 5, outline);
    q(a - 2, -18, 9, 3, outline);
    q(a, -18, 6, 3, cloth);
    q(a + 1, -18, 5, 2, 0x60cfc3);
    q(a + 3, -18, 3, 1, 0xe8fff1);
    p(a, -16, cyan);
    p(a - 3, -14, brass);
    q(a - 6, -18, 3, 4, outline);
    q(a - 6, -17, 2, 2, brass);
    q(a + 5, -20, 2, 2, cream);
    p(a + 6, -20, Pearl);
    int hand = (pose == 2 ? -3 : 0) + (boost ? -2 : 0);
    q(4, -10 + hand, 3, 3, outline);
    q(5, -10 + hand, 2, 2, brass);
    q(7, -9 + hand, 1, 4, bronze);
    q(6, -7 + hand, 3, 2, brass);
    q(5, -5 + hand, 5, 1, cream);
    p(7, -4 + hand, brass);
    c.glow(x + dir * (a + 6), base - 19, 8, 0xffb967, 91);
    c.glow(x + dir * 7, base - 5 + hand, 9, 0xff9e3c, 124);
}
void actor(Canvas& c, const Game& g) {
    const auto& p = g.p;
    if (g.mode == Mode::Dying)
        return;
    int x = ir(p.x), y = ir(p.y);
    if (p.on >= 0)
        c.oval(x, y - 1, 8, 1, Black, 151);
    bool boost = p.dashing > 0;
    int pose = boost ? 3 : p.on < 0 ? (p.vy < 0 ? 2 : 3) : p.land > .01f ? 4 : std::abs(p.vx) > 10 ? 1 : 0;
    if (boost) {
        for (int i = 0; i < 6; i++) {
            int a = x - p.facing * (i * 6 + 3);
            c.wash(a - 3, y - 18 + i % 3, 7, 13 - (i % 3), Ice, 95 - i * 13);
            c.h(a - 4, y - 15 + (i * 5) % 9, 9, Teal);
        }
    }
    c.glow(x, y - 13, 34, 0xffb162, 29);
    c.glow(x + p.facing * 14, y - 16, 28, 0xffdb83, 22, 16);
    diver(c, x, y, p.facing, g.playTime, p.gait, pose,
          p.invul > .08f && g.roomTime > .7f && int(p.invul * 14) % 3 == 0, boost);
    if (p.invul > .12f && g.roomTime > .7f)
        c.ring(x, y - 11, 13, 15, Ice, 78);
    if (g.ring.life > .43f) {
        int u = x + p.facing * 7, v = y - 7;
        c.glow(u, v, 21, Gold, 107);
        c.ring(u, v, 7, 7, Pearl, 173);
    }
}
void symbol(Canvas& c, int x, int y, int id, Ink col) {
    switch (id) {
    case 0: // handheld bell
        c.v(x, y - 5, 1, col);
        c.h(x - 1, y - 4, 3, col);
        c.v(x - 2, y - 3, 5, col);
        c.v(x + 2, y - 3, 5, col);
        c.h(x - 4, y + 2, 9, col);
        c.h(x - 1, y + 4, 3, col);
        break;
    case 1: // boot
        c.rect(x - 3, y - 3, 4, 6, col);
        c.rect(x, y + 1, 5, 3, col);
        c.h(x - 4, y + 3, 9, col);
        c.h(x - 3, y - 1, 3, Black);
        c.h(x - 6, y, 2, col);
        break;
    case 2: // gas bladder
        c.ring(x, y - 1, 3, 4, col);
        c.v(x, y + 2, 3, col);
        c.h(x - 1, y + 4, 3, col);
        c.dot(x + 4, y - 4, col);
        c.dot(x - 1, y - 2, col);
        break;
    case 3: // receiver
        c.h(x - 3, y - 3, 7, col);
        c.rect(x - 5, y - 2, 3, 2, col);
        c.rect(x + 3, y - 2, 3, 2, col);
        c.rect(x - 3, y + 1, 7, 3, col);
        c.rect(x - 2, y, 5, 2, col);
        c.h(x - 1, y + 1, 3, Black);
        break;
    case 4: // shell
        c.line(x, y - 5, x + 4, y, col);
        c.line(x + 4, y, x, y + 5, col);
        c.line(x, y + 5, x - 4, y, col);
        c.line(x - 4, y, x, y - 5, col);
        c.v(x, y - 1, 3, col);
        break;
    case 5: // lock
        c.ring(x, y - 1, 2, 3, col);
        c.rect(x - 3, y - 1, 7, 5, col);
        c.v(x, y, 2, Black);
        break;
    case 6: // heart
        c.h(x - 3, y - 3, 3, col);
        c.h(x + 1, y - 3, 3, col);
        c.rect(x - 4, y - 2, 9, 3, col);
        c.h(x - 3, y + 1, 7, col);
        c.h(x - 2, y + 2, 5, col);
        c.h(x - 1, y + 3, 3, col);
        c.dot(x, y + 4, col);
        break;
    case 7: // location
        c.line(x - 3, y + 2, x, y - 2, col);
        c.line(x, y - 2, x + 3, y + 2, col);
        c.dot(x, y + 1, col);
        break;
    default:
        c.h(x - 4, y, 9, col);
        c.v(x, y - 4, 9, col);
        c.rect(x - 1, y - 1, 3, 3, col);
        break;
    }
}
void object(Canvas& c, const Game& g, const Item& v) {
    bool taken = g.taken(v);
    auto& a = palette(g.room().zone);
    int x = v.x, y = v.y, bob = ir(2 * std::sin(g.playTime * 3.2f + x));
    if (taken && v.type == Object::Memory)
        return;
    switch (v.type) {
    case Object::Phone:
        c.rect(x - 11, y - 39, 23, 39, Black);
        c.box(x - 10, y - 37, 21, 37, 0x42646a);
        c.rect(x - 8, y - 33, 17, 28, 0x0b232c);
        c.rect(x - 7, y - 31, 15, 20, 0x143a42);
        c.rect(x - 11, y - 38, 23, 4, 0x356760);
        c.h(x - 10, y - 39, 21, Ice);
        c.rect(x - 12, y - 35, 25, 2, 0x0b171f);
        c.h(x - 7, y - 34, 15, 0x88efc9);
        c.v(x - 9, y - 33, 29, 0x74a996);
        c.v(x + 9, y - 33, 29, 0x285d5c);
        c.rect(x - 7, y - 13, 15, 11, 0x132c34);
        c.h(x - 11, y - 4, 23, 0x415857);
        c.curve(x - 5, y - 19, x - 10, y - 3, x, y - 10, 0x090e17);
        symbol(c, x, y - 23, 3, Ice);
        c.light(x, y - 39, Ice, 151);
        c.glow(x, y - 24, 23, 0x31ebc1, 57);
        c.oval(x, y - 46, 2, 2, Ice);
        c.v(x, y - 50, 3, Teal);
        break;
    case Object::Boot:
    case Object::Lung:
        c.rect(x - 12, y - 6, 25, 6, Black);
        c.rect(x - 9, y - 9, 19, 4, a.rim);
        c.h(x - 11, y - 8, 23, a.lit);
        c.h(x - 8, y - 4, 17, a.fern);
        if (!taken) {
            c.glow(x, y - 21, 37, 0xffb120, 80);
            c.ring(x, y - 22 + bob, 12, 12, Gold, 161);
            c.ring(x, y - 22 + bob, 14, 14, Gold, 68);
            symbol(c, x, y - 22 + bob, v.type == Object::Boot ? 1 : 2, Pearl);
            c.light(x, y - 9, Gold, 158);
            c.dot(x - 10, y - 31 + bob, Pearl);
        }
        break;
    case Object::Bell:
        c.chain(x, 0, x, y - 51, 2, Black, a.rim);
        c.glow(x, y - 34, 71, taken ? Ice : Gold, 48);
        bell(c, x, y - 17, 37, taken ? Ice : Gold, true, true);
        break;
    case Object::Memory:
        c.glow(x, y - 14, 25, Gold, 82);
        symbol(c, x, y - 13 + bob, 4, Gold);
        c.v(x, y - 14 + bob, 3, Pearl);
        c.light(x, y - 12 + bob, Gold, 99);
        for (int j = 0; j < 5; j++) {
            float t = j + g.playTime * 1.6f;
            c.dot(x + ir(9 * std::sin(j * 2 + t)), y - 13 + ir(std::cos(t * 1.35f) * 9), Gold, 157);
        }
        break;
    case Object::Lever:
        c.rect(x - 10, y - 8, 21, 8, Black);
        c.h(x - 9, y - 7, 19, 0x8d5837);
        c.line(x, y - 6, x + (taken ? 9 : -9), y - 22, a.lit);
        c.line(x + 1, y - 6, x + (taken ? 10 : -8), y - 22, a.rim);
        c.oval(x, y - 6, 3, 3, a.fern);
        c.oval(x + (taken ? 9 : -9), y - 22, 4, 3, taken ? Teal : g.cleared() ? Gold : Red);
        if (!taken)
            c.light(x - 10, y - 22, g.cleared() ? Gold : Red, 151);
        break;
    case Object::Note:
        c.rect(x - 2, y - 18, 4, 18, a.rock);
        c.rect(x - 8, y - 22, 17, 14, Black);
        c.rect(x - 7, y - 21, 15, 12, 0x684938);
        c.h(x - 7, y - 21, 15, 0xa47b4b);
        c.rect(x - 4, y - 20, 8, 10, 0xe4c38a);
        c.h(x - 3, y - 18, 5, 0x775236);
        c.h(x - 3, y - 16, 4, 0x775236);
        c.h(x - 3, y - 14, 6, 0x775236);
        c.dot(x + 2, y - 12, Red);
        c.dot(x, y - 25 + bob, Gold);
        c.glow(x, y - 18, 14, Gold, 43);
        break;
    case Object::Sever:
    case Object::Signal: {
        int sign = v.type == Object::Signal ? 1 : -1;
        c.rect(x - 9, y - 23, 19, 23, Black);
        c.rect(x - 7, y - 22, 15, 19, a.rock);
        c.rect(x - 6, y - 21, 13, 10, 0x152028);
        c.h(x - 8, y - 24, 17, a.lit);
        c.rect(x - 12, y - 6, 25, 6, 0x120e1a);
        c.h(x - 12, y - 6, 25, a.fern);
        if (sign == 1)
            symbol(c, x, y - 16, 3, Blood);
        else {
            c.line(x - 4, y - 19, x + 4, y - 12, Ice);
            c.line(x + 4, y - 19, x - 4, y - 12, Ice);
            c.ring(x - 3, y - 12, 2, 1, Ice);
            c.ring(x + 3, y - 12, 2, 1, Ice);
        }
        c.light(x, y - 25, sign == 1 ? Blood : Ice);
        break;
    }
    case Object::Stamp: {
        Ink col = v.id == RedStamp ? Blood : Ice;
        c.rect(x - 13, y - 9, 27, 9, Black);
        c.h(x - 12, y - 9, 25, a.lit);
        c.h(x - 9, y - 5, 19, a.rim);
        if (!taken) {
            c.rect(x - 9, y - 16, 19, 6, a.rock);
            c.h(x - 8, y - 16, 17, a.fern);
            c.rect(x - 3, y - 23, 7, 7, 0x664339);
            c.oval(x, y - 24, 5, 5, col);
            c.h(x - 8, y - 11, 17, col);
            c.glow(x, y - 18, 22, col, g.cleared() ? 107 : 42);
            if (!g.cleared())
                symbol(c, x, y - 36, 5, Blood);
        }
        break;
    }
    case Object::Letter:
        c.rect(x - 17, y - 19, 35, 19, Black);
        c.h(x - 20, y - 20, 41, a.lit);
        c.rect(x - 14, y - 17, 29, 13, 0x392531);
        c.h(x - 12, y - 15, 25, 0x925544);
        if (g.cleared()) {
            c.rect(x - 10, y - 35 + bob, 21, 12, 0xffdfa0);
            c.line(x - 10, y - 34 + bob, x, y - 28 + bob, 0x9c654e);
            c.line(x, y - 28 + bob, x + 10, y - 34 + bob, 0x9c654e);
            c.oval(x, y - 28 + bob, 2, 2, Red);
            c.glow(x, y - 28, 32, Gold, 70);
        } else
            symbol(c, x, y - 12, 5, Blood);
        break;
    case Object::Home:
        c.rect(x - 14, y - 39, 3, 39, a.dark);
        c.rect(x + 12, y - 39, 3, 39, a.dark);
        c.rect(x - 18, y - 40, 37, 4, Black);
        c.h(x - 19, y - 40, 39, a.lit);
        c.v(x, y - 36, 10, Gold);
        bell(c, x, y - 12, 16, Gold, true);
        c.light(x, y - 13, Gold, 165);
        break;
    }
}
void door(Canvas& c, const Game& g, const Door& e, int dir) {
    if (e.target < 0)
        return;
    int x = e.x, y = e.y;
    bool open = g.open(e);
    Ink light = open ? Ice : 0xe96945;
    auto& a = palette(g.room().zone);
    if (dir < 2) {
        int sign = dir ? 1 : -1;
        c.rect(x - 12, y - 39, 25, 39, 0x040811);
        c.h(x - 13, y - 39, 27, a.rim);
        c.h(x - 13, y - 37, 26, a.rock);
        c.rect(x - 11 * sign - 1, y - 36, 3, 36, a.rock);
        c.v(x - 13 * sign, y - 37, 36, a.rim);
        if (!open) {
            for (int j = -8; j <= 8; j += 4) {
                c.v(x + j, y - 35, 35, a.rim);
                c.v(x + j + 1, y - 35, 35, a.rock);
            }
            c.rect(x - 11, y - 24, 23, 12, Black);
            symbol(c, x, y - 19, 5, light);
        } else {
            int u = x + ir(1.5f * std::sin(g.playTime * 4));
            for (int i = 0; i < 2; i++) {
                c.line(u - 2 * sign + i, y - 23, u + 2 * sign + i, y - 19, light);
                c.line(u + 2 * sign + i, y - 19, u - 2 * sign + i, y - 15, light);
            }
        }
        c.glow(x, y - 21, 21, light, 52);
        c.h(x - 7, y - 36, 15, light);
    } else {
        c.rect(x - 16, y - 38, 33, 38, Black);
        c.oval(x, y - 38, 16, 13, Black);
        c.ring(x, y - 38, 16, 13, a.rim);
        c.rect(x - 15, y - 37, 31, 36, 0x0c1722);
        c.v(x - 16, y - 37, 37, a.rim);
        c.v(x + 16, y - 37, 37, a.rim);
        for (int i = -12; i <= 12; i += 4)
            c.v(x + i, y - 35, 34, open ? 0x0f2631 : a.rock);
        c.h(x - 15, y - 37, 31, a.fern);
        c.h(x - 14, y - 36, 29, a.rock);
        c.h(x - 13, y - 4, 27, a.rim);
        c.h(x - 17, y - 2, 35, Black);
        c.h(x - 16, y - 1, 33, light);
        c.rect(x - 5, y - 47, 11, 8, 0x1b2a32);
        c.h(x - 4, y - 46, 9, light);
        if (!open) {
            c.line(x - 13, y - 34, x + 13, y - 5, a.rim);
            c.line(x + 13, y - 34, x - 13, y - 5, a.rim);
            c.rect(x - 6, y - 25, 13, 11, Black);
            symbol(c, x, y - 20, 5, light);
        } else {
            int dy = dir == 2 ? -1 : 1;
            for (int n = 0; n < 2; n++) {
                int v = y - 20 + (n ? 4 : -2) * dy + ir(1.5f * std::sin(g.playTime * 4));
                c.line(x - 4, v - 3 * dy, x, v + dy, light);
                c.line(x + 4, v - 3 * dy, x, v + dy, light);
            }
        }
        c.glow(x, y - 24, 23, light, 60);
        c.light(x, y - 46, light, 111);
    }
}
void knot(Canvas& c, const Game& g, const Knot& k, int idx) {
    bool active = g.currentKnot() == &k;
    bool done = g.cleared();
    for (int i = 0; i < g.sequence; i++)
        if (g.room().pattern[i] == idx)
            done = true;
    int x = k.x, y = k.y;
    Ink light = active ? Gold : done ? Ice : 0x996254;
    c.rect(x - 2, y - 2, 5, 21, Black);
    c.v(x + 1, y - 1, 18, 0x586662);
    c.rect(x - 6, y + 14, 13, 4, 0x252b2d);
    c.h(x - 5, y + 14, 11, light);
    c.oval(x, y, 9, 10, Black);
    c.ring(x, y, 9, 10, scale(light, 166));
    c.ring(x, y, 7, 8, scale(light, 90));
    symbol(c, x, y, 0, light);
    if (active) {
        float phase = .5f + .5f * std::sin(g.playTime * 5);
        c.glow(x, y, 30, Gold, ir(66 + 41 * phase));
        c.ring(x, y, 13 + ir(phase * 3), 14 + ir(phase * 3), Gold, ir(177 - 110 * phase));
        int v = y - 17 - ir(phase * 3);
        c.line(x - 3, v - 2, x, v + 1, Pearl);
        c.line(x, v + 1, x + 3, v - 2, Pearl);
        if (d2(g.p.x, g.p.y - 10, float(x), float(y)) < sq(g.options().assist ? 64.f : 47.f)) {
            c.ring(x, y, 11, 12, Pearl);
            c.glow(x, y, 16, Gold, 90);
        }
    }
}
void relay(Canvas& c, const Game& g) {
    auto* pair = g.currentPair();
    if (!pair)
        return;
    float t = g.playTime;
    bool on = g.charged();
    for (int i = 0; i < 2; i++) {
        int x = i ? pair->bx : pair->ax, y = i ? pair->by : pair->ay;
        bool act = i ? on : !on;
        Ink col = i ? Ice : Gold;
        c.rect(x - 17, y - 4, 35, 5, Black);
        c.h(x - 16, y - 4, 33, col);
        c.rect(x - 14, y - 2, 29, 2, scale(col, act ? 192 : 113));
        c.glow(x, y - 5, 29, col, act ? 103 : 48, 14);
        int top = y - 28 - ir(2 * std::sin(t * 4));
        if (act) {
            c.line(x - 4, top - 10, x, top - 7, col);
            c.line(x, top - 7, x + 4, top - 10, col);
        }
        if (i) {
            c.oval(x, top - 4, 2, 2, col);
            c.v(x, top - 2, 4, col);
            c.h(x - 3, top - 1, 7, col);
            c.line(x, top + 1, x - 2, top + 5, col);
            c.line(x, top + 1, x + 2, top + 5, col);
        } else if (!on)
            symbol(c, x, top, 0, col);
        if (!i && on) {
            // The imprint stays on the first pad while the player crosses.
            c.oval(x, y - 15, 6, 6, Gold, 139);
            c.wash(x - 4, y - 10, 9, 7, Gold, 120);
            c.h(x - 3, y - 16, 6, Pearl);
            for (int j = 0; j < 3; j++)
                c.h(x - 6, y - 6 - ((j * 7 + int(t * 9)) % 16), 13, 0x49392f);
            c.glow(x, y - 14, 21, Gold, 62);
        }
    }
    if (on)
        for (int j = 0; j < 14; j++) {
            float u = std::fmod((j / 14.f) + t * .36f, 1.f);
            int x = ir(pair->ax + (pair->bx - pair->ax) * u);
            int y = ir(pair->ay + (pair->by - pair->ay) * u - 14 - 30 * std::sin(u * Pi));
            c.dot(x, y, Ice, 190);
        }
}
void block(Canvas& c, const Game& g, const Platform& f) {
    if (f.kind == Kind::Land)
        return;
    auto pos = position(f, g.roomTime);
    int x = ir(pos.x), y = ir(pos.y), w = f.w;
    auto& a = palette(g.room().zone);
    if (f.kind == Kind::Echo) {
        if (g.ring.reveal <= 0) {
            for (int i = 1; i < w; i += 4)
                c.dot(x + i, y + ir(1.1f * std::sin(i * .38f + g.playTime * 3)), Ice,
                      ir(107 + 62 * std::sin(g.playTime * 4 + i * .18f)));
            c.v(x, y - 1, 3, Teal);
            c.v(x + w - 1, y - 1, 3, Teal);
            return;
        }
        int amp = g.ring.reveal < 1.1f ? ir(171 + 82 * std::sin(g.ring.reveal * 25)) : 230;
        c.wash(x, y, w, 5, 0x46dccf, amp * 2 / 3);
        c.wash(x, y, w, 1, 0xcaffec, amp);
        c.glow(x + w / 2, y, w * 2 / 3, 0x54ffe6, 61, 12);
        c.h(x + 3, y + 5, w - 6, 0x176a78);
        for (int i = 2; i < w - 3; i += 5)
            c.v(x + i, y + 2, 2 + int(mix(i) % 5), Teal);
        c.dot(x, y, Pearl);
        c.dot(x + w - 1, y, Pearl);
        return;
    }
    bool move = f.kind != Kind::Grate;
    Ink top = move ? Gold : a.lit;
    if (move) {
        if (f.kind == Kind::Lift)
            for (int j = 2; j < w; j += w - 6) {
                c.v(x + j, 0, y, Black);
                c.v(x + j + 1, 0, y, a.rim);
                for (int v = 0; v < y; v += 7)
                    c.dot(x + j + 1, v, a.fern);
            }
        if (f.kind == Kind::Drift) {
            for (int i = 0; i <= 12; i++)
                c.dot(f.x + w / 2 + i * f.travel / 12, y + 3, a.fern);
        }
    }
    c.rect(x, y, w, 6, a.dark);
    c.h(x + 1, y, w - 2, top);
    c.h(x + 1, y + 1, w - 2, a.fern);
    c.h(x + 1, y + 5, w - 2, a.rim);
    for (int i = 1; i < w - 5; i += 7) {
        c.h(x + i, y + 2, 5, a.rim);
        c.dot(x + i, y + 3, a.fern);
    }
    for (int j : {x + 3, x + w - 6}) {
        c.rect(j, y + 3, 3, 5, a.rock);
        c.h(j, y + 3, 3, move ? Gold : a.fern);
        c.dot(j + 1, y + 6, a.rim);
    }
    if (!move && g.room().zone == Zone::Reed) {
        Dice d{uint32_t(x + y)};
        for (int i = 0; i < 3; i++)
            spray(c, d, x + d.range(1, w - 2), y + 4, d.range(6, 18), a.rim, a.fern, 1);
    }
}

namespace {
void warning(Canvas& c, int x, int y, int w, int h, float progress) {
    Ink a = 0xff3d34;
    int pulse = ir(52 + 31 * std::sin(progress * 21));
    c.wash(x, y, w, h, a, pulse * 2 / 3);
    if (w < h) {
        c.v(x, y, h, a);
        c.v(x + w - 1, y, h, a);
        for (int i = 0; i < h; i += 11)
            c.h(x + w / 2 - 1, y + i, 3, Blood);
        c.h(x, y + h - 1, w, Pearl);
    } else {
        c.h(x, y, w, a);
        c.h(x, y + h - 1, w, a);
        for (int i = 0; i < w; i += 12)
            c.v(x + i, y + h / 2 - 1, 3, Blood);
    }
}
void teeth(Canvas& c, int x, int y, int n, int step, int sign, Ink z) {
    for (int j = 0; j < n; j++) {
        int len = 3 + int(mix(unsigned(j)) % 5);
        c.poly({{x + step * j, y}, {x + step * (j + 1) - 1, y}, {x + step * j + step / 2, y + len * sign}}, z);
        c.dot(x + step * j + 1, y, 0x844638);
    }
}
void eye(Canvas& c, int x, int y, int r, Ink sclera, int dir, float blink) {
    c.oval(x, y, r + 2, r + 1, 0x0d0711);
    c.ring(x, y, r + 2, r + 1, 0x66383b);
    int h = std::max(1, ir(r * .78f * blink));
    c.oval(x, y, r, h, sclera);
    c.oval(x + dir, y, std::max(1, r / 3), h, 0x180a1b);
    if (h > 2)
        c.dot(x + dir + 1, y - 2, Pearl);
}
void eel(Canvas& c, int x, int y, int dir, float t, bool fast) {
    Ink body = fast ? 0x482438 : 0x28203b, edge = fast ? 0xee9379 : 0x9076a0;
    int loop = fast ? 11 : 20;
    for (int j = loop; j >= 0; j--) {
        float s = j / float(loop);
        int u = x - dir * (26 + j * 11), v = y + ir(std::sin(j * .50f + t * 3) * s * 25);
        int r = ir(14 * (1 - s) + 3);
        c.oval(u, v, 15, r, Black);
        c.oval(u, v - 2, 13, r - 3, body);
        c.curve(u - dir * 5, v - r, u - dir * 13, v, u - dir * 5, v + r, edge, 126);
        c.line(u, v - r, u - dir * 5, v - r - 7, edge, 166);
        if (j % 2 == 0) {
            c.rect(u - 3, v - 7, 5, 6, 0x54455a);
            c.dot(u - 1, v - 4, 0xf5ae7a);
        }
    }
    int h = x - dir * 20;
    c.oval(h, y, 26, 21, Black);
    c.oval(h, y - 3, 24, 17, body);
    c.oval(h + dir * 8, y + 3, 17, 11, 0x10091a);
    for (int j = 0; j < 7; j++) {
        int u = x - dir * (j * 4);
        c.line(u, y - 6, u - dir, y - 2 + (j % 3), 0xe5c1aa);
        c.line(u, y + 10, u + dir, y + 3 + (j % 3), 0xfadcab);
    }
    c.curve(h, y - 17, h + dir * 6, y - 38, h + dir * 29, y - 24, edge);
    c.glow(h + dir * 26, y - 23, 27, 0xffd591, 128);
    c.oval(h + dir * 28, y - 23, 4, 4, Pearl);
    eye(c, h - dir * 3, y - 9, 6, 0xff604a, dir, 1);
    c.glow(h - dir * 3, y - 9, 19, Blood, 89);
    c.line(h - dir * 10, y + 3, h - dir * 20, y + 14, edge);
}
} // namespace
void trap(Canvas& c, const Game& g, const Trap& v) {
    auto state = sample(v, g.roomTime);
    int x = v.x, y = v.y, w = v.reach;
    float t = g.roomTime;
    Dice d{mix(unsigned(x + int(t * 23)))};
    switch (v.type) {
    case Danger::Thorn:
        for (int i = 0; i < w; i += 5) {
            int h = d.range(7, 10);
            c.poly({{x + i - 1, y}, {x + i + 2, y - h}, {x + i + 5, y}}, 0x831e35);
            c.line(x + i, y - 1, x + i + 2, y - h, Blood);
            c.dot(x + i + 2, y - h, Pearl);
        }
        c.h(x, y - 1, w, 0xeb4235);
        c.glow(x + w / 2, y - 1, w, Blood, 38, 10);
        break;
    case Danger::Steam:
        c.rect(x - w / 2 - 2, y - 3, w + 4, 5, Black);
        for (int j = -w / 2; j <= w / 2; j += 4)
            c.rect(x + j, y - 2, 2, 4, 0x90514a);
        if (state.warning || state.live) {
            c.h(x - w / 2, y - 3, w, state.live ? Pearl : Blood);
            c.glow(x, y - 2, w + 4, Blood, state.live ? 155 : 85);
            for (int j = 0; j < 11; j++)
                c.dot(x + d.range(-w / 2, w / 2), y - d.range(3, 19), Gold, 163);
        }
        if (state.live) {
            int h = ir(state.h);
            for (int i = 0; i < w; i++) {
                int z = std::max(1, h - d.range(0, 12));
                c.wash(x - w / 2 + i, y - z, 1, z, i % 3 ? 0xff8541 : 0xfff4c4, d.range(144, 230));
            }
            c.glow(x, y - h / 2, 28, Blood, 134, h);
            for (int i = 0; i < 11; i++)
                c.oval(x + d.range(-w / 2, w / 2), y - h + d.range(-3, 7), d.range(2, 7), d.range(3, 9), 0xffdfbf,
                       d.range(63, 108));
        }
        break;
    case Danger::Ray:
        for (int j : {x, x + w}) {
            c.oval(j, y, 6, 6, Black);
            c.ring(j, y, 5, 5, 0x9f4941);
            c.light(j, y, (state.warning || state.live) ? Blood : 0x77223b);
        }
        if (state.warning)
            warning(c, x, y - 3, w, 7, state.cycle);
        if (state.live) {
            c.rect(x, y - 2, w, 5, Blood);
            c.h(x, y, w, Pearl);
            c.glow(x + w / 2, y, w * 2 / 3, Blood, 154, 14);
        }
        break;
    case Danger::Wisp: {
        int u = ir(state.x) + 6, b = ir(state.y) + 5;
        for (int a = -1; a <= 1; a++) {
            c.curve(u + a * 3, b + 2, u + a * 3 + ir(6 * std::sin(t * 5)), b + 10, u + a * 6,
                    b + ir(13 + 4 * std::sin(t * 3 + a)), 0xf47270, 176);
        }
        c.oval(u, b - 1, 8, 6, 0x581f3c);
        c.ring(u, b - 1, 7, 5, Blood);
        c.h(u - 8, b + 2, 17, 0xff7951);
        c.oval(u, b - 3, 4, 3, 0xff4934);
        c.h(u - 2, b - 4, 4, Pearl);
        c.v(u, b - 4, 3, Black);
        c.glow(u, b, 24, Blood, 97);
        break;
    }
    case Danger::Jaw: {
        int h = ir(state.y) + 20;
        c.chain(x, 0, x, h - 12, 2, Black, 0x6a4644);
        c.oval(x, h - 14, 13, 13, Black);
        c.oval(x, h - 11, 10, 9, 0x62253c);
        c.oval(x, h - 7, 9, 6, 0x110717);
        teeth(c, x - 9, h - 10, 6, 3, 1, 0xffb787);
        for (int j : {-1, 1}) {
            c.line(x + 13 * j, h - 17, x + 11 * j, h - 3, 0xdd5d3c);
            c.line(x + 11 * j, h - 3, x + 5 * j, h + 1, 0xff9868);
        }
        eye(c, x, h - 17, 4, Blood, 0, state.warning ? 1.f : .55f);
        if (state.warning)
            warning(c, x - 10, h, 21, y - h, state.cycle);
        if (state.live)
            c.glow(x, h - 8, 23, Blood, 75);
        break;
    }
    case Danger::Listener: {
        auto& h = g.hunter;
        bool awake = h.time > 0;
        int u = awake ? ir(h.x) : x, b = awake ? ir(h.y) : y;
        for (int j = -2; j <= 2; j++) {
            int z = ir(std::sin(t * 2 + j * 3) * 17);
            c.curve(x + 7 * j, 0, x + z + j * 15, 33, u + j * 3, b, 0x070a15, 255, 3);
            c.curve(x + 7 * j, 0, x + z + j * 15, 33, u + j * 3, b, 0x693d53, 122);
        }
        if (awake && h.time > 1.86f) {
            int tx = ir(h.targetX), ty = ir(h.targetY);
            c.line(u, b, tx, ty, Blood, 161);
            c.ring(tx, ty, 14, 14, Blood);
            c.ring(tx, ty, ir((h.time - 1.86f) * 34) + 5, ir((h.time - 1.86f) * 34) + 5, Blood, 135);
        }
        c.oval(u, b, 12, 11, 0x060b13);
        c.ring(u, b, 12, 11, 0x4d3348);
        c.oval(u, b + 2, 9, 8, 0x55243b);
        c.oval(u, b + 3, 7, 6, Black);
        teeth(c, u - 6, b - 1, 4, 3, 1, 0xce9f93);
        eye(c, u, b - 5, 6, awake ? Blood : 0xa98777, ir((g.p.x - u) / 180.f), awake ? 1.f : .22f);
        if (awake)
            c.glow(u, b, 26, Blood, 80);
        break;
    }
    default:
        break;
    }
}
void apparition(Canvas& c, const Game& g) {
    const int id = g.room().id;
    const float t = g.playTime, s = g.apparition;
    const int look = ir(g.p.x);
    auto child = [&](int x, int y, int a, int lean) {
        if (a <= 0)
            return;
        int z = x + lean;
        c.oval(z, y - 21, 6, 7, 0x01040a, a);
        for (int j = 0; j < 7; j++) {
            int u = z + j * 2 - 6;
            c.line(u, y - 19, u - 1, y - 9 + (j % 3), 0x030510, a);
        }
        c.wash(x - 4, y - 15, 9, 10, 0x050913, a);
        c.wash(x - 6, y - 8, 13, 4, 0x080b14, a);
        c.wash(x - 3, y - 5, 2, 5, 0x080710, a);
        c.wash(x + 2, y - 5, 2, 5, 0x080710, a);
        c.wash(x - 4, y - 15, 10, 2, 0x8d342b, a);
        c.dot(z - 3, y - 21, 0xffc889, a);
        c.dot(z + 1, y - 21, 0xffc889, a);
        c.line(z + 4, y - 24, z + 5, y - 18, 0x537781, a * 2 / 3);
    };
    auto hand = [&](int x, int y, int dir, int a) {
        c.line(x, y, x + dir * 4, y + 29, 0x0a0a12, a);
        c.wash(x - 2, y + 3, 6, 17, 0x0b0a16, a);
        c.oval(x, y, 5, 7, 0x090a15, a);
        for (int j = -2; j <= 2; j++) {
            int u = x + j * 2;
            c.line(u, y - 2, x + j * 3, y - 8, 0x050a10, a);
            c.line(x + j * 3, y - 8, x + j * 4, y - 14 + std::abs(j) * 2, 0x050611, a);
            c.dot(x + j * 4, y - 14 + std::abs(j) * 2, 0x967971, a / 2);
        }
    };
    if (id == 0) {
        if (!(g.run().seen & bit(18)))
            child(379, 218, 216, -2);
        else if (s > 0) {
            int dist = ir(23 * std::min(1.f, 2.f * (1.25f - s)));
            child(379, 218 + dist, ir(172 * clampf((s - .75f) * 2, 0, 1)), 3);
            for (int j = 0; j < 3; j++)
                c.ring(379, 219 + 4 * j, ir((1.25f - s) * 30) + 6, 2, 0x88cec6, ir(90 * s));
        }
    }
    if (id == 2 && s > 0) {
        int x = clampi(int(480 - g.p.x * .59f), 70, 414);
        int a = ir(clampf(s * .78f, 0, 1) * 245);
        for (int i = 0; i < 3; i++)
            child(x + i * 19, 218, a / (i + 1), ir(3 * std::sin(t + i)));
        c.glow(157, 194, 31, 0xc23c26, a / 3);
    }
    if (id == 4 && s > 0) {
        int a = ir(228 * clampf(s * 1.76f, 0, 1));
        for (int x : {120, 240, 360}) {
            int y = 130 + ir(std::sin(t * 1.61f + x) * 7);
            c.oval(x, y, 15, 18, 0x03121a, a);
            c.oval(x, y + 3, 10, 14, 0x5a825e, a * 3 / 4);
            for (int sign : {-1, 1}) {
                c.oval(x + sign * 4, y, 3, 5, 0x090911, a);
                c.dot(x + sign * 4 + (look < x ? -1 : 1), y, 0xcbe4b4, a);
                hand(x + sign * 19, y + 3, sign, a);
            }
            c.oval(x, y + 10, 3, 4, 0x0a0a10, a);
        }
    }
    if (id == 10 && s > 0) {
        int a = ir(208 * clampf(s * 2, 0, 1));
        for (int x : {55, 173, 307, 425})
            child(x, 181, a, 3);
    }
    if (id == 20 && s > 0) {
        for (int i = 0; i < 7; i++) {
            int x = 45 + i * 65, y = 118;
            c.oval(x, y, 14, 8, 0x0a0412, 189);
            c.oval(x, y, 10, 4, 0xb1332c, ir(s * 88));
            c.oval(x + clampi((look - x) / 65, -5, 5), y, 2, 5, 0x0e0a13);
            if (s > .45f)
                c.dot(x + 1, y - 2, Gold);
        }
    }
    if (id == 27 && s > 0) {
        int a = ir(238 * clampf(s, 0, 1));
        for (int j = 0; j < 15; j++) {
            int x = 31 * j + 24, y = 163 + ((j * 37) % 19) + ir(std::sin(j + t) * 1.1f);
            int dx = clampi((look - x) / 38, -3, 3);
            c.oval(x, y + 20, 13, 13, 0x080817, a);
            c.oval(x, y, 9, 12, 0x080817, a);
            c.oval(x + dx, y, 6, 8, 0x947883, a);
            for (int k : {-1, 1})
                c.oval(x + dx + 3 * k, y - 1, 1, 2, Black, a);
            c.oval(x + dx, y + 5, 2, 2, Black, a);
        }
    }
    if (id == 30 && s > 0) {
        int count = clampi(ir((2.8f - s) * 6), 1, 7);
        for (int i = 0; i < count; i++)
            child(25 + i * 63, 173, ir(215 * clampf(s, 0, 1)), i % 2 ? 3 : -4);
        for (int i = 0; i < 5; i++)
            c.line(189 + 6 * i, 128, 193 + 6 * i, 138, 0xb96449, ir(101 * s));
    }
    if (id == 31 && s > 0) {
        int x = ir(560 - (2.2f - s) * 410);
        c.glow(x, 148, 127, 0xffdabd, 135, 33);
        c.wash(x - 38, 133, 77, 31, Black, 184);
        for (int j = 0; j < 3; j++)
            child(x + j * 22 - 22, 161, 231, j - 2);
        c.light(x - 41, 145, 0xff9954);
    }
    if (id == 34 && s > 0) {
        int alpha = ir(clampf(s * .85f, 0, 1) * 233);
        for (int j = 0; j < 9; j++)
            hand(67 + j * 44, 225 + ir(12 * std::sin(t * 4 + j)), j % 2 ? 1 : -1, alpha);
    }
    if (id == 39 && s > 0) {
        child(389, 218, ir(clampf(s, 0, 1) * 225), -3);
        c.glow(419, 191, 32, Blood, ir(80 * s));
    }
    if ((id == 11 || id == 28 || id == 29 || id == 26) && g.ring.life > 0 && g.has(West)) {
        int ghost = clampi(ir(g.ring.x) + ((g.ring.x > 240) ? -82 : 82), 34, 446);
        child(ghost, 215, ir(g.ring.life * 216), 4);
    }
}
void beast(Canvas& c, const Game& g) {
    if (!g.room().boss)
        return;
    int id = g.room().boss;
    float t = g.playTime;
    int x = 240, y = 90 + ir(std::sin(t * 1.72f) * 4);
    bool alive = !g.cleared() || g.win > 0;
    int dir = g.p.x > x ? 1 : -1;
    if (!alive && id != 4)
        return;
    if (id == 1) {
        Ink leaf = 0x143834, pink = 0xbd5455;
        for (int i = 0; i < 15; i++) {
            int end = i * 34;
            int ctrl = ir(std::sin(t * .77f + i * 1.48f) * 85);
            c.curve(x, y, end + ctrl, 55, end, i % 2 ? Water : 0, 0x050f19, 255, 7);
            c.curve(x, y, end + ctrl, 54, end, i % 2 ? Water : 0, leaf, 230, 4);
            c.curve(x, y, end + ctrl, 54, end, i % 2 ? Water : 0, 0x436349, 158);
        }
        for (int i = 0; i < 18; i++) {
            float a = i * Tau / 18 + std::sin(t * .83f) * .11f;
            float r = (i % 2 == 0 ? 61.f : 49.f) + 4 * std::sin(t * 2 + i);
            int u = x + ir(std::cos(a) * r), v = y + ir(std::sin(a) * r * .78f);
            int dx = ir(std::sin(a) * 16), dy = ir(-std::cos(a) * 14);
            c.poly({{x, y}, {(x + u) / 2 + dx, (y + v) / 2 + dy}, {u, v}, {(x + u) / 2 - dx, (y + v) / 2 - dy}},
                   i % 2 ? 0x6a2940 : 0x412337);
            c.curve(x, y, (x + u) / 2 + dx, (y + v) / 2 + dy, u, v, pink, 146, 2);
            c.line(x, y, u, v, 0xd2624a, 126);
            c.oval(u, v, 4, 4, 0x40162c);
            c.oval(u, v, 2, 2, 0xed785a);
        }
        c.oval(x, y, 33, 30, 0x160b1b);
        c.ring(x, y, 32, 29, pink);
        c.oval(x, y + 3, 21, 23, Black);
        teeth(c, x - 21, y - 11, 12, 4, 1, 0xf1bc85);
        teeth(c, x - 20, y + 17, 10, 4, -1, 0xd89175);
        for (int i = -16; i <= 16; i += 6)
            c.line(x + i, y - 9, x + i + 3, y + 14, 0xa7625d, 216);
        eye(c, x - 12, y - 17, 8, Gold, dir, 1);
        eye(c, x + 12, y - 17, 8, Gold, dir, 1);
        c.glow(x, y - 3, 56, Blood, 57);
    } else if (id == 2) {
        gears(c, x - 55, y + 12, 40, 0x2b1224, 0x834039, t * .25f);
        gears(c, x + 55, y + 12, 40, 0x271321, 0x88412d, -t * .25f);
        for (int s : {-1, 1})
            for (int j = 0; j < 4; j++) {
                int u = x + s * (39 + j * 11);
                c.curve(x + s * 27, y + 19, u + s * 11, y + 42, u, -10, Black, 255, 9);
                c.curve(x + s * 27, y + 20, u + s * 11, y + 42, u, -10, 0x713529, 214, 3);
            }
        c.oval(x, y, 51, 49, Black);
        c.oval(x, y, 48, 46, 0x471e24);
        c.ring(x, y, 46, 44, 0xce6943);
        c.oval(x, y, 40, 39, 0x1e0c18);
        c.oval(x, y + 6, 32, 27, 0x7c1d19);
        int warm = ir(21 + 4 * std::sin(t * 3));
        c.oval(x, y + 7, warm, warm, 0xdf4422);
        c.oval(x, y + 9, 17, 17, Gold);
        c.glow(x, y + 6, 60, 0xeb561a, 123);
        for (int i = -24; i <= 24; i += 8) {
            c.rect(x + i - 2, y - 13, 5, 46 - std::abs(i) / 3, 0x351018);
            c.v(x + i + 2, y - 12, 43 - std::abs(i) / 3, 0xa74521);
        }
        teeth(c, x - 25, y - 7, 9, 6, 1, 0xc36844);
        eye(c, x, y - 19, 12, 0xff8843, 2 * dir, 1);
        c.glow(x, y - 17, 20, Gold, 105);
        for (int j = 0; j < 18; j++) {
            float a = j * Tau / 18;
            c.oval(x + ir(43 * std::cos(a)), y + ir(42 * std::sin(a)), 2, 2, 0x9c4a30);
        }
    } else if (id == 3) {
        int u = ir(262 + 102 * std::sin(t * .78f));
        int s = std::cos(t * .78f) > 0 ? 1 : -1;
        if (g.attack.type != Event::Rush || !g.attack.live())
            eel(c, u, y - 8, s, t, false);
    } else if (id == 5) {
        for (int s : {-1, 1})
            for (int j = 0; j < 6; j++) {
                int d = 22 + j * 14, v = 74 + j * 14;
                int u = x + s * (d + 58), h = v - 26 + ir(22 * std::sin(t * 2.6f + j * .3f));
                c.poly({{x, 89}, {u, h - 17}, {u - s * 28, h + 31}, {x, 133}}, j % 2 == 0 ? 0x685a50 : 0x4f4b48);
                c.line(x, 116, u, h - 15, 0xb69774);
                c.line(u, h - 15, u - 28 * s, h + 31, 0x2b2027);
                if (j % 2 == 0)
                    c.h(u - 15, h, 17, 0x7f4333);
            }
        // A folded funeral mask hangs below the steel walkway.
        int cy = 146 + ir(std::sin(t * 1.9f) * 3);
        for (int j = -5; j <= 5; j++) {
            int u = x + j * 7;
            c.curve(u, 54 + std::abs(j) * 4, u + j * 3, 99, x + j * 4, cy - 4, 0x1c101d, 195, 2);
            c.oval(u, 57 + std::abs(j) * 4, 2, 3, 0x835344);
        }
        c.oval(x, cy, 26, 32, 0x16101c);
        for (int j = -29; j < 30; j++) {
            int w = ir(std::sqrt(1 - sq(j / 30.f)) * 23 * (j > 4 ? 1 - (j - 4) * .009f : 1.f));
            for (int i = -w; i <= w; i++) {
                int q = std::abs(i) * 4 + std::max(0, j - 15) * 3;
                Ink color = tint(0xcebd93, 0x5d3434, q);
                c.dot(x + i, cy + j, shift(color, int(mix((j + 31) * 86 + i) % 13) - 6));
            }
        }
        for (int s : {-1, 1}) {
            eye(c, x + s * 10, cy - 6, 6, 0x742025, dir, .75f);
            c.oval(x + s * 10 + dir, cy - 6, 1, 2, 0xff9542);
            c.line(x + s * 11, cy - 1, x + s * 13, cy + 13, 0x632432);
            c.line(x + s * 10, cy + 1, x + s * 12, cy + 19, 0x713536, 142);
            c.curve(x + s * 19, cy - 17, x + s * 14, cy - 22, x + s * 4, cy - 17, 0x392129);
            c.line(x + s * 19, cy - 6, x + s * 21, cy + 3, 0xc99d7f);
        }
        c.oval(x, cy + 14, 6, 11, 0x270e1a);
        c.oval(x, cy + 14, 4, 9, 0x060410);
        teeth(c, x - 5, cy + 6, 4, 3, 1, 0x9f6651);
        c.v(x, cy - 26, 25, 0xf8ce88);
        c.oval(x, cy - 21, 3, 4, Red);
        c.dot(x - 1, cy - 22, Gold);
    } else
        colossus(c, 240 + ir(std::sin(t * .74f) * 9), 174 + ir(std::sin(t) * 3), t, alive, false);
}
void attacks(Canvas& c, const Game& g) {
    const auto& a = g.attack;
    if (g.room().boss == 5 && g.fighting()) {
        int x = g.roomTime < 1.35f ? 240 : ir(a.x), y = g.roomTime < 1.35f ? 54 : ir(a.y);
        c.glow(x, y, 36, 0xff413b, 94);
        c.poly({{x - 7, y - 10}, {x + 7, y - 10}, {x + 9, y + 11}, {x + 1, y + 7}, {x - 9, y + 11}}, 0xffddb1);
        c.oval(x, y - 7, 7, 7, 0xe6c798);
        c.h(x - 7, y - 8, 15, 0x56131e);
        c.h(x - 4, y - 8, 9, Blood);
        c.v(x, y - 6, 9, 0x823a32);
        for (int j : {-1, 1})
            c.line(x + 3 * j, y - 2, x + j * 13, y + ir(5 * std::sin(g.playTime * 9)), 0xffb995);
        c.glow(x, y - 8, 14, Blood, 132);
        return;
    }
    if (a.type == Event::None)
        return;
    int x = ir(a.x), y = ir(a.y), px = ir(a.pos());
    float t = g.playTime;
    if (!a.live()) {
        if (a.type == Event::Roots) {
            warning(c, x - 13, 40, 27, 179, a.age);
            if (a.lane)
                for (int s : {-1, 1})
                    warning(c, x + s * 103 - 11, 40, 23, 179, a.age);
        } else {
            int h = a.type == Event::Wave ? 15 : 13;
            warning(c, 0, y - h, W, 2 * h, a.age);
            int dir = a.speed > 0 ? 1 : -1;
            int entry = dir > 0 ? 14 : W - 14;
            if (a.type != Event::Beam)
                c.glow(entry, y, 64, Blood, 169, 30);
        }
        return;
    }
    if (a.type == Event::Roots) {
        for (int i = -a.lane; i <= a.lane; i++) {
            int u = x + 103 * i;
            c.glow(u, 128, 32, Blood, 136, 154);
            c.poly({{u - 12, 219}, {u - 10, 80}, {u, 19}, {u + 11, 90}, {u + 12, 219}}, 0x6d1828);
            for (int j = 0; j < 14; j++) {
                int v = 45 + j * 13, jit = ir(4 * std::sin(t * 11 + j));
                c.line(u - 7 + jit, v, u + 6 + jit, v + 8, 0xff8053);
                c.line(u + 7 + jit, v, u - 6 + jit, v + 8, 0xc42932);
            }
            c.v(u, 41, 176, Gold);
        }
    } else if (a.type == Event::Wave) {
        c.oval(px, 203, 12, 15, Blood);
        c.oval(px, 203, 8, 11, Gold);
        c.oval(px, 201, 4, 7, Pearl);
        c.glow(px, 201, 47, 0xff5323, 188);
        for (int j = 0; j < 7; j++) {
            int s = a.speed > 0 ? -1 : 1;
            c.line(px, 203 + j * 2, px + s * (18 + j * 4), 203 + ir(std::sin(t * 10 + j) * 11), Blood, 192);
        }
    } else if (a.type == Event::Rush) {
        eel(c, px, y, a.speed > 0 ? 1 : -1, t, true);
    } else {
        c.rect(0, y - 9, W, 19, 0xb82233);
        c.rect(0, y - 5, W, 11, 0xff6037);
        c.rect(0, y - 2, W, 5, Pearl);
        c.glow(240, y, 398, Blood, 116, 26);
    }
}
void sparks(Canvas& c, const Game& g) {
    for (auto& v : g.particles) {
        if (v.life >= v.ttl)
            continue;
        int x = ir(v.x), y = ir(v.y);
        float f = 1 - v.life / v.ttl;
        int alpha = ir(f * 255);
        Ink ink = Gold;
        switch (v.type) {
        case Fx::Note:
            ink = v.variant < 3 ? Ice : Pearl;
            break;
        case Fx::Bubble:
            ink = Ice;
            c.ring(x, y, 2, 2, Ice, alpha);
            break;
        case Fx::Spark:
            ink = v.variant >= 2 ? Gold : Pearl;
            break;
        case Fx::Dash:
            ink = Ice;
            c.h(x - 1, y, ir(5 * f), Teal);
            break;
        case Fx::Dust:
            ink = 0x73908d;
            break;
        case Fx::Hit:
            ink = Blood;
            break;
        case Fx::Drops:
            ink = 0x64cff3;
            break;
        default:
            ink = Teal;
            break;
        }
        c.dot(x, y, ink, alpha);
        if (v.variant < 2)
            c.dot(x + 1, y, ink, alpha);
        if (v.variant == 0 && f > .55f)
            c.glow(x, y, 4, ink, 73);
    }
    if (g.ring.life > 0) {
        auto& q = g.ring;
        int u = ir(q.x), v = ir(q.y);
        float f = q.life / .78f;
        int r = ir(6 + (1 - f) * 241);
        c.ring(u, v, r, r, Ice, ir(209 * f));
        c.ring(u, v, r - 4, r - 4, Teal, ir(184 * f));
        if (f > .5f)
            c.ring(u, v, r - 9, r - 9, Pearl, ir((f - .5f) * 214));
    }
}
} // namespace tide::art
