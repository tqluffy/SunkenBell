#include "paint.hpp"
#include <cstdio>
#include <cwchar>
#include <cstring>

namespace tide {
namespace {
constexpr auto L = Align::Left, C = Align::Center, R = Align::Right;
constexpr Ink Panel = 0x07121e, Rule = 0x22434c, Edge = 0x4d7670, Subtle = 0x728f92;
void fog(Canvas& c, int depth = 160) {
    c.wash(0, 0, W, H, 0x010510, depth);
}
void diamond(Canvas& c, int x, int y, int size, Ink ink) {
    c.line(x - size, y, x, y - size, ink);
    c.line(x, y - size, x + size, y, ink);
    c.line(x + size, y, x, y + size, ink);
    c.line(x, y + size, x - size, y, ink);
}
void rule(Canvas& c, int x, int y, int width, Ink ink = Rule) {
    c.h(x + 2, y, width - 4, ink);
    c.dot(x, y, ink);
    c.dot(x + width - 1, y, ink);
}
void panel(Canvas& c, int x, int y, int width, int height) {
    c.wash(x + 3, y + 4, width, height, Black, 142);
    c.wash(x, y, width, height, Panel, 244);
    c.box(x, y, width, height, 0x1c3641);
    for (int a : {-1, 1})
        for (int b : {-1, 1}) {
            int u = x + (a > 0 ? width - 1 : 0), v = y + (b > 0 ? height - 1 : 0);
            c.line(u - 7 * a, v, u, v, Edge);
            c.line(u, v, u, v - 6 * b, Edge);
            c.dot(u, v, Black);
            c.dot(u - a, v - b, 0xa4845c);
        }
}
void selection(Canvas& c, int x, int y, int width, int height, int alpha = 36) {
    for (int i = 0; i < width; i++) {
        int amount = alpha * std::min(i * 5 + 20, width - i) / width;
        c.wash(x + i, y, 1, height, 0xf6af56, amount);
    }
    c.h(x + 4, y + height - 1, width * 3 / 5, 0x745138);
    c.dot(x + width * 3 / 5 + 5, y + height - 1, Amber);
    diamond(c, x + 7, y + height / 2, 4, Gold);
    c.dot(x + 7, y + height / 2, Pearl);
}
void key(Canvas& c, int x, int y, const char* str, Ink col = Bone) {
    int w = microWidth(str) + 8;
    c.rect(x, y + 1, w, 11, Black);
    c.rect(x, y, w, 10, 0x172838);
    c.box(x, y, w, 11, 0x536965);
    c.h(x + 1, y + 9, w - 2, 0x2c424a);
    c.micro(x + 4, y + 2, str, col);
}
void titleText(Canvas& c, int x, int y, const wchar_t* name, const char* extra, int w) {
    c.text(x, y, name, Pearl, 16, L, 2);
    c.micro(x + w - 1, y + 6, extra, Dim, R, 2);
    rule(c, x, y + 22, w);
}
// The HUD only prints unsigned counters. This small bounded writer avoids
// pulling the CRT floating-point formatting machinery into the game binary.
template <class Char, class... Args>
void counters(Char* out, size_t capacity, const Char* format, Args... numbers) {
    if (!capacity)
        return;
    const uint64_t values[] = {uint64_t(numbers)..., 0};
    size_t at = 0, number = 0;
    auto append = [&](Char value) {
        if (at + 1 < capacity)
            out[at++] = value;
    };
    while (*format) {
        if (*format != '%') {
            append(*format++);
            continue;
        }
        ++format;
        int width = 1;
        if (*format == '0') {
            ++format;
            if (*format >= '1' && *format <= '9')
                width = int(*format++ - '0');
        }
        if (*format != 'd' && *format != 'u')
            break;
        ++format;
        uint64_t value = values[std::min(number++, sizeof...(numbers))];
        Char temp[24]{};
        int digits = 0;
        do {
            temp[digits++] = Char('0' + value % 10);
            value /= 10;
        } while (value);
        for (int j = digits; j < width; j++)
            append(Char('0'));
        while (digits)
            append(temp[--digits]);
    }
    out[at] = 0;
}
void clockText(char* out, size_t n, uint64_t ticks) {
    uint64_t seconds = ticks / 120;
    counters(out, n, "%02d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
}
void note(Canvas& c, int x, int y, int width, const wchar_t* str) {
    c.text(x + width / 2, y, str, Dim, 12, C);
}
void nav(Canvas& c, const Game& g, int y, bool replay = false) {
    const auto* a = g.tr(L"选择", L"Select");
    const auto* b = replay ? g.tr(L"回看", L"Replay") : g.tr(L"确定", L"Confirm");
    int x = 133;
    key(c, x, y, g.pad ? "D-PAD" : "W S", Dim);
    c.text(x + (g.pad ? 43 : 30), y - 1, a, Dim);
    key(c, 224, y, g.pad ? "A" : "E", Gold);
    c.text(243, y - 1, b, Bone);
    key(c, 300, y, g.pad ? "B" : "ESC", Dim);
    c.text(g.pad ? 318 : 330, y - 1, g.tr(L"返回", L"Back"), Dim);
}
constexpr Text choices[] = {Text{L"继续下潜", L"Continue"}, Text{L"新的故事", L"New Story"},
                            Text{L"异潮挑战", L"Undertow"}, Text{L"潮汐档案", L"Archives"},
                            Text{L"游戏设置", L"Settings"}, Text{L"关于作者", L"About"},
                            Text{L"退出游戏", L"Quit"}};
constexpr Text pauseItems[] = {Text{L"继续下潜", L"Continue"},    Text{L"查看地图", L"Map"},
                               Text{L"潜水日志", L"Dive Log"},    Text{L"操作手册", L"Field Guide"},
                               Text{L"本室重试", L"Retry Room"},  Text{L"游戏设置", L"Settings"},
                               Text{L"返回标题", L"Title Screen"}};
} // namespace
void Renderer::titleLogo(const Game& g) {
    auto& c = image;
    if (g.english()) {
        // A separate stacked English wordmark leaves the hanging bell unobscured.
        for (int i = 0; i < 2; i++) {
            int y = i == 0 ? 19 : 51, size = i == 0 ? 34 : 39, gap = i == 0 ? 1 : 5;
            const wchar_t* word = i == 0 ? L"SUNKEN" : L"BELL";
            c.text(114, y + 2, word, 0x102932, size, C, gap);
            c.text(113, y, word, Pearl, size, C, gap);
        }
        Dice dust{88621};
        for (int i = 0; i < 740; i++) {
            int x = dust.range(29, 194), y = dust.range(22, 94);
            if (red(c.at(x, y)) > 140)
                c.dot(x, y, 0x233439, dust.range(32, 118));
        }
        c.h(44, 102, 56, 0x81603f);
        c.h(126, 102, 56, 0x81603f);
        diamond(c, 113, 102, 4, Gold);
        c.dot(113, 102, Gold);
        c.dot(103, 102, Gold);
        c.dot(123, 102, Gold);
        return;
    }
    c.text(42, 25, L"沉铃", 0x102932, 68, L, 2);
    c.text(41, 23, L"沉铃", 0xf4e7c9, 68, L, 2);
    Dice d{88621};
    // Distress only the lettering and let flecks fall below its baseline.
    for (int i = 0; i < 850; i++) {
        int x = d.range(41, 179), y = d.range(29, 90);
        Ink a = c.at(x, y);
        if (red(a) > 130) {
            c.dot(x, y, 0x443334, d.range(20, 134));
            if (y > 70 && i % 5 == 0)
                c.v(x, y, d.range(1, 7), scale(a, 102));
        }
    }
    c.rect(181, 59, 13, 26, 0xa53329);
    c.box(182, 60, 11, 24, 0xd36b45);
    c.text(181, 60, L"雾", 0xffdb9b, 12);
    c.text(181, 71, L"汀", 0xffdb9b, 12);
    c.micro(115, 100, "SUNKEN BELL", 0xdfb376, C, 4);
    c.h(40, 102, 17, 0x81603f);
    c.h(174, 102, 17, 0x81603f);
    c.dot(59, 102, Gold);
    c.dot(171, 102, Gold);
}
void Renderer::menu(const Game& g) {
    auto& c = image;
    switch (g.mode) {
    case Mode::Title: {
        for (int i = 0; i < 7; i++) {
            bool active = g.cursor == i, disabled = i == 0 && !g.availableSlots();
            int y = 117 + 17 * i;
            Ink text = disabled ? 0x425257 : active ? Pearl : 0x94aaa9;
            if (active) {
                selection(c, 60, y - 2, 124, 18, 47);
                c.v(49, y - 1, 4, Gold);
                art::bell(c, 49, y + 11, 9, Gold, true);
                c.glow(48, y + 9, 17, Gold, 70);
            }
            c.text(active ? 91 : 86, y - (g.english() ? 1 : 0), g.tr(choices[i]), text, 14, L,
                   g.english() ? 1 : 3);
        }
        c.micro(17, 254, "V0.1.3", 0x62777a);
        c.micro(460, 254, "03 : 17", 0x76a099, R, 2);
        c.text(g.english() ? 69 : 78, 246,
               g.pad ? g.tr(L"十字键  选择     A  确定", L"D-pad  Select     A  Confirm")
                     : g.tr(L"↑ ↓  选择     回车  确定", L"Up / Down  Select     Enter  Confirm"),
               0x92a3a2);
        break;
    }
    case Mode::About: {
        // A return-address slip with a perforated stamp and a round postmark.
        fog(c, 135);
        constexpr Ink paper = 0xe2c798, ink = 0x241d24, sepia = 0x7e5039, redInk = 0xa13927;
        c.wash(45, 26, 399, 209, Black, 176);
        c.grad(40, 21, 400, 208, 0xedd9ad, 0xc8a776);
        c.rect(45, 26, 390, 198, paper);
        c.box(47, 28, 386, 194, 0xaa8555);
        for (int i = 0; i < 36; i++) {
            int x = 46 + i * 11;
            c.line(x, 21, x + 3, 23, (i % 2) ? redInk : 0x355052);
            c.line(x, 226, x + 3, 228, (i % 2) ? redInk : 0x355052);
        }
        Dice rng{22822};
        c.speck(41, 21, 398, 207, 6, rng);
        c.text(66, 44, g.tr(L"关于作者", L"About"), redInk, 14, L, 2);
        c.micro(g.english() ? 140 : 146, 49, "/   RETURN ADDRESS", sepia, L, 1);
        c.text(63, 68, Creator, ink, 24, L, 2);
        c.rect(349, 47, 45, 52, redInk);
        c.box(352, 50, 39, 46, paper);
        for (int i = 0; i < 9; i++) {
            c.oval(351 + 5 * i, 47, 1, 1, paper);
            c.oval(351 + 5 * i, 98, 1, 1, paper);
        }
        for (int j = 0; j < 10; j++) {
            c.oval(349, 50 + 5 * j, 1, 1, paper);
            c.oval(393, 50 + 5 * j, 1, 1, paper);
        }
        art::bell(c, 371, 78, 21, 0xf9db8a, false, true);
        c.micro(371, 88, "03.17", paper, C, 1);
        for (int j = 0; j < 3; j++)
            for (int x = 331; x <= 401; x++)
                c.dot(x, 84 + 4 * j + ir(2 * std::sin(x * .23f)), 0x36222a, 124);
        c.ring(328, 88, 22, 22, 0x71372c, 205);
        c.ring(328, 88, 19, 19, 0x71372c, 161);
        if (g.english())
            c.micro(328, 85, "WT", 0x76372b, C, 2);
        else
            c.text(328, 81, L"雾汀", 0x76372b, 12, C);
        rule(c, 61, 108, 358, 0x9d764a);
        for (int i = 0; i < contact::Count; i++) {
            const auto& entry = Contacts[i];
            int top = contact::rowY(i);
            bool on = g.cursor == i;
            if (on) {
                c.rect(contact::Left, top, contact::Width, contact::Height, 0x263b3f);
                c.v(contact::Left, top, contact::Height, redInk);
                c.v(contact::Left + 1, top, contact::Height, redInk);
            }
            c.text(contact::LabelX, top + 4, g.tr(entry.label), on ? Gold : sepia, 14, L, 1);
            int size = 14;
            while (size > 11 && measure(entry.value, size) > contact::ValueWidth)
                --size;
            c.text(contact::ValueX, top + 4 + (14 - size) / 2, entry.value, on ? Pearl : ink, size);
            if (on) {
                c.box(contact::CopyX, top + 6, 8, 9, Dim);
                c.rect(contact::CopyX + 3, top + 9, 8, 9, 0x263b3f);
                c.box(contact::CopyX + 3, top + 9, 8, 9, Gold);
            }
        }
        if (g.copyStatus && g.modeTime < 2.2f) {
            const wchar_t* state = g.copyStatus < 0 ? g.tr(L"剪贴板正忙，请重试", L"Clipboard busy. Try again.")
                                                    : g.tr(Contacts[g.cursor].copied);
            c.text(240, 200, state, redInk, 12, C);
        } else
            c.micro(240, 205, "WUTING    /    SUNKEN BELL", sepia, C, 2);
        c.text(240, 237,
               g.pad ? g.tr(L"方向键  选择      A  复制      B  返回", L"D-pad  Choose      A  Copy      B  Back")
                     : g.tr(L"点击或回车复制           Esc  返回", L"Click or press Enter to copy      Esc  Back"),
               Bone, 12, C);
        break;
    }
    case Mode::Pause: {
        fog(c, 171);
        panel(c, 121, 20, 238, 227);
        titleText(c, 142, 33, g.tr(L"暂停", L"Paused"), g.english() ? "DIVE ON HOLD" : "PAUSED", 196);
        for (int i = 0; i < 7; i++) {
            int y = 64 + i * 21;
            if (g.cursor == i)
                selection(c, 160, y - 2, 172, 19);
            c.text(g.english() ? 191 : 199, y, g.tr(pauseItems[i]), g.cursor == i ? Gold : Bone, 14, L,
                   g.english() ? 1 : 3);
        }
        rule(c, 142, 215, 196);
        c.text(240, 224,
               g.cursor == 4 ? g.tr(L"恢复体力，重置本室未完成的机关", L"Heal and reset unfinished puzzles here.")
               : g.cursor == 6 ? g.tr(L"保存进度并返回标题", L"Save and return to the title screen.")
                               : g.tr(L"已收集的物件会自动保存", L"Items are saved as you collect them."),
               Dim, 12, C);
        break;
    }
    case Mode::Continue: {
        fog(c);
        panel(c, 70, 39, 340, 193);
        titleText(c, 91, 54, g.tr(L"继续下潜", L"Continue"), "DIVE LOG", 298);
        for (int i = 0; i < 2; i++) {
            auto& r = g.data.runs[i];
            int y = 92 + i * 48;
            bool on = g.cursor == i;
            if (on)
                selection(c, 91, y - 6, 304, 43);
            c.text(117, y, i ? g.tr(L"异潮挑战", L"Undertow") : g.tr(L"故事模式", L"Story"), on ? Gold : Bone, 14,
                   L, 1);
            c.text(235, y, g.tr(g.world[r.room].name), on ? Pearl : Dim, 14);
            wchar_t info[90];
            counters(info, 90,
                     g.tr(L"大钟 %d / 3    遗物 %d / 12    房间 %d / %d",
                          L"Bells %d/3     Relics %d/12     Rooms %d/%d"),
                     bits(r.flags & Bells), bits(r.relics), bits(r.visited),
                     (r.flags & Post) ? RoomCount : MainRooms);
            c.text(117, y + 18, info, Dim);
        }
        nav(c, g, 204);
        break;
    }
    case Mode::Seed: {
        fog(c);
        panel(c, 62, 26, 356, 218);
        titleText(c, 82, 41, g.tr(L"异潮挑战", L"Undertow"), g.english() ? "TIDE SEED" : "UNDERTOW", 316);
        note(c, 82, 74, 316,
             g.tr(L"同一潮号会重现同一组地形、敌人和铃桩顺序",
                  L"A seed repeats the layout, enemies and bell order."));
        char str[16];
        counters(str, sizeof str, "%06u", g.custom);
        for (int i = 0; i < 6; i++) {
            bool selected = g.cursor == i;
            int x = 138 + 36 * i;
            char ch[] = {str[i], 0};
            c.micro(x + 11, 108, ch, selected ? Gold : Bone, C, 1, 4);
            c.h(x - 1, 134, 24, selected ? Gold : Rule);
            if (selected) {
                c.micro(x + 10, 96, "+", Gold, C);
                c.micro(x + 10, 141, "-", Gold, C);
            }
        }
        c.text(240, 157,
               g.pad ? g.tr(L"左右移位    上下改数    Y 随机    X 今日",
                            L"L/R Digit    U/D Change    Y Random    X Today")
                     : g.tr(L"左右移位    上下改数    Shift 随机    J 今日",
                            L"A/D Digit    W/S Change    Shift Random    J Today"),
               Bone, 12, C);
        note(c, 82, 178, 316,
             g.tr(L"使用独立存档。潮号 000000 会改为 000001", L"Separate save. Seed 000000 becomes 000001."));
        rule(c, 82, 200, 316);
        c.text(240, 213,
               g.pad ? g.tr(L"A 开始潜水       B 返回", L"A  Start dive       B  Back")
                     : g.tr(L"回车 开始潜水       Esc 返回", L"Enter  Start dive       Esc  Back"),
               Gold, 12, C);
        break;
    }
    case Mode::Confirm: {
        fog(c, 176);
        panel(c, 70, 79, 340, 113);
        const wchar_t *heading = L"", *body = L"";
        switch (g.question) {
        case Question::Replace:
            heading = g.selectedSlot ? g.tr(L"重新开始异潮挑战？", L"Restart Undertow?")
                                     : g.tr(L"重新开始故事？", L"Start a new story?");
            body = g.tr(L"这将替换该模式的当前进度。已解锁的结局会保留。",
                        L"Replace this save? Unlocked endings will stay.");
            break;
        case Question::ToTitle:
            heading = g.tr(L"返回标题？", L"Return to title?");
            body = g.tr(L"下次继续时，将从这间房的入口出发。", L"You'll resume at this room's entrance.");
            break;
        case Question::Exit:
            heading = g.tr(L"退出《沉铃》？", L"Quit Sunken Bell?");
            body = g.tr(L"沿线的灯会为你留着。", L"We'll leave the lights on for you.");
            break;
        case Question::Sever:
            heading = g.tr(L"剪断海缆？", L"Cut the cable?");
            body = g.tr(L"从此，雾汀再也无法和岸上通话。", L"Wuting will lose its last link to shore.");
            break;
        case Question::Signal:
            heading = g.tr(L"接通广播？", L"Go on air?");
            body = g.tr(L"沿海的所有人都能听见她的声音。", L"Everyone on the coast will hear her voice.");
            break;
        case Question::Recall:
            heading = g.tr(L"带她一起回家？", L"Take her home?");
            body = g.tr(L"掌心传来熟悉的敲击。一下，又一下。", L"A familiar tap against my palm. Then another.");
            break;
        }
        c.text(240, 94, heading, Pearl, 16, C, 1);
        c.text(240, 123, body, Dim, 12, C);
        for (int i = 0; i < 2; i++) {
            int x = 177 + 100 * i;
            if (g.cursor == i)
                selection(c, x - 22, 151, 96, 22);
            c.text(x, 154, i ? g.tr(L"取消", L"Cancel") : g.tr(L"确定", L"Confirm"), g.cursor == i ? Gold : Bone,
                   14, L, g.english() ? 0 : 3);
        }
        break;
    }
    default:
        break;
    }
}
void Renderer::hud(const Game& g) {
    auto& c = image;
    int maxhp = g.hpMax();
    c.wash(6, 6, 25 + maxhp * 11 + bits(g.run().flags & Tools) * 15, 19, Black, 197);
    for (int i = 0; i < maxhp; i++) {
        int x = 16 + i * 11;
        art::symbol(c, x, 15, 6, i < g.run().hp ? 0xe64e39 : 0x42333c);
        if (i < g.run().hp) {
            c.h(x - 3, 13, 2, 0xffb768);
            c.dot(x + 2, 13, 0xff7445);
        }
    }
    int toolX = 22 + maxhp * 11;
    art::symbol(c, toolX, 15, 0, g.ring.cool > 0 ? 0x787166 : Gold);
    if (g.has(Boot)) {
        toolX += 15;
        art::symbol(c, toolX, 15, 1, g.p.boostUsed || g.p.cooldown > 0 ? 0x465453 : Ice);
    }
    if (g.has(Lung)) {
        toolX += 15;
        art::symbol(c, toolX, 15, 2, g.p.airUsed ? 0x465453 : Ice);
    }
    if (g.ring.cool > 0)
        c.h(11, 23, ir((1 - g.ring.cool / .88f) * maxhp * 10), Gold);
    else if (g.ring.reveal > 0)
        c.h(11, 23, ir(g.ring.reveal / (g.options().assist ? 8.f : 4.7f) * maxhp * 10), Ice);
    c.wash(379, 6, 95, 19, Black, 179);
    for (int j = 0; j < 3; j++) {
        bool on = g.has(uint32_t(West) << j);
        art::symbol(c, 389 + 14 * j, 15, 0, on ? Gold : 0x47545b);
    }
    art::symbol(c, 434, 15, 4, Gold);
    char number[64];
    counters(number, sizeof number, "%02d/12", bits(g.run().relics));
    c.micro(468, 13, number, Pearl, R);
    if (g.options().clock || g.run().seed) {
        clockText(number, sizeof number, g.run().ticks);
        c.wash(413, 26, 61, 11, Black, 146);
        c.micro(468, 29, number, Bone, R);
    }
    if (g.fighting()) {
        c.wash(174, 5, 132, 30, Black, 189);
        c.text(240, 7, g.tr(BossNames[g.room().boss]), 0xffc190, 14, C, g.english() ? 0 : 2);
        int n = g.room().steps();
        for (int i = 0; i < n; i++) {
            int x = 240 + i * 14 - n * 7;
            c.rect(x, 26, 11, 3, i < g.sequence ? Gold : 0x50313a);
            if (i == g.sequence)
                c.h(x, 26, 11, Blood);
        }
    } else if (g.banner > 0) {
        int alpha = ir(238 * clampf(g.banner * 2, 0, 1));
        c.wash(151, 6, 178, 22, Black, alpha * 2 / 3);
        c.text(240, 10, g.tr(g.room().name), Pearl, 14, C, g.english() ? 0 : 2, alpha);
    } else if (g.currentKnot() || g.currentPair()) {
        int n = g.room().steps();
        for (int i = 0; i < n; i++) {
            int x = 240 + i * 14 - (n - 1) * 7;
            diamond(c, x, 15, 4, i < g.sequence ? Ice : i == g.sequence ? Gold : Subtle);
            if (i <= g.sequence)
                c.dot(x, 15, Pearl);
        }
    }
    auto target = g.nearTarget();
    auto k = g.currentKnot();
    bool ready = k && d2(g.p.x, g.p.y - 10, float(k->x), float(k->y)) < sq(g.options().assist ? 64.f : 47.f);
    auto pads = g.currentPair();
    bool imprint = pads && g.standing(pads->ax, pads->ay) && !g.charged();
    ready = ready || imprint;
    if (target || ready) {
        const wchar_t* info = imprint ? g.tr(L"留下残影", L"Leave echo") : ready ? g.tr(L"敲铃", L"Ring") : L"";
        if (!ready) {
            if (target.item)
                info = (g.taken(*target.item) && target.item->type == Object::Bell)
                           ? g.tr(L"回听", L"Listen again")
                           : g.tr(ItemNames[int(target.item->type)]);
            else {
                auto& d = g.room().exits[target.door];
                info = !g.open(d)         ? g.tr(L"查看门锁", L"Check lock")
                       : target.door == 2 ? g.tr(L"上行", L"Go up")
                                          : g.tr(L"下行", L"Go down");
            }
        }
        const auto* action = g.button(ready ? Ring : Use);
        int keyWidth = measure(action) + 9;
        int width = measure(info) + keyWidth + 13;
        int u = clampi(ir(g.p.x) - width / 2, 5, W - width - 4), v = std::max(36, ir(g.p.y) - 50 - 8);
        c.wash(u, v, width, 17, Black, 215);
        c.rect(u + 3, v + 1, keyWidth, 15, 0x192931);
        c.box(u + 3, v + 1, keyWidth, 15, Edge);
        c.text(u + 7, v + 1, action, Gold);
        c.text(u + keyWidth + 8, v + 1, info, Pearl);
    }
    // Bind action labels at draw time, including hints queued before pausing.
    auto hintLine = [&](const wchar_t* format, std::initializer_list<Key> keys) {
        wchar_t line[256]{};
        auto next = keys.begin();
        int n = 0;
        for (auto ch = format; *ch && n < 255; ch++) {
            if (*ch == '%' && next != keys.end()) {
                for (auto p = g.button(*next++); *p && n < 255; p++)
                    line[n++] = *p;
            } else
                line[n++] = *ch;
        }
        if (measure(line) > 462) {
            c.text(240, 252,
                   g.tr(L"暂停后查看操作手册或按键绑定", L"Pause to see your controls or edit bindings."), Bone,
                   12, C);
        } else
            c.text(240, 252, line, Bone, 12, C);
    };
    if (g.toastTime > 0 || g.hintTime > 0 || g.retryTime > .12f) {
        const wchar_t* msg = g.retryTime > .12f ? g.tr(L"继续按住以重试本房间", L"Keep holding to retry this room")
                             : g.toastTime > 0 ? g.tr(g.toast)
                                               : g.tr(g.hint);
        c.wash(0, 249, W, 21, Black, 215);
        if (g.hintTime > 0 && !g.toastTime && g.retryTime <= .12f) {
            switch (g.room().id) {
            case 0:
                hintLine(g.tr(L"% / % 移动    长按 % 跳得更远    % 调查",
                              L"% / % Move    Hold % to jump farther    % Inspect"),
                         {Left, Right, Jump, Use});
                break;
            case 1:
                hintLine(g.tr(L"% 敲铃显出暗路，% 调查或乘升降机",
                              L"% reveals hidden paths. % inspects or rides a lift."),
                         {Ring, Use});
                break;
            case 2:
                hintLine(g.tr(L"向西去温室，向东去机房。按 % 打开地图",
                              L"Garden west, works east. Press % for the map."),
                         {MapKey});
                break;
            case 7:
                hintLine(g.tr(L"跳至半空时按 % 冲刺，越过断梁", L"Press % in midair to dash across the gap."),
                         {Dash});
                break;
            case 6:
                if (g.has(Boot))
                    hintLine(g.tr(L"按 % 朝面向的方向冲刺", L"Press % to dash forward."), {Dash});
                else
                    c.text(240, 252, msg, Bone, 12, C);
                break;
            default:
                c.text(240, 252, msg, Bone, 12, C);
                break;
            }
        } else
            c.text(240, 252, msg, g.toastTime > 0 ? Gold : Bone, 12, C);
        if (g.retryTime > .12f)
            c.h(160, 268, ir(g.retryTime / .72f * 160), Gold);
    } else if (g.room().id <= 2 || g.room().id == 7 || g.room().id == 17) {
        c.wash(0, 249, W, 21, Black, 194);
        if (g.has(Boot))
            hintLine(g.tr(L"% 跳跃    % 敲铃    % 冲刺    % 交互    % 地图",
                          L"% Jump    % Ring    % Dash    % Use    % Map"),
                     {Jump, Ring, Dash, Use, MapKey});
        else
            hintLine(g.tr(L"% / % 移动    % 跳跃    % 敲铃    % 交互    % 地图",
                          L"% / % Move    % Jump    % Ring    % Use    % Map"),
                     {Left, Right, Jump, Ring, Use, MapKey});
    }
    if (g.saveLight > .1f && !g.saveFailed) {
        c.dot(469, 240, Ice);
        diamond(c, 469, 240, 3, Teal);
    }
}

void Renderer::options(const Game& g) {
    auto& c = image;
    auto& o = g.options();
    fog(c, g.cursor == option::Brightness ? 74 : 171);
    panel(c, 70, 13, 340, 245);
    titleText(c, 91, 25, g.tr(L"游戏设置", L"Settings"), "OPTIONS", 298);
    static constexpr Text names[option::Count] = {{L"语言 / Language", L"Language / 语言"},
                                                  {L"声音", L"Volume"},
                                                  {L"亮度", L"Brightness"},
                                                  {L"辅助潜水", L"Dive Assist"},
                                                  {L"画面震动", L"Screen Shake"},
                                                  {L"显示计时", L"Show Timer"},
                                                  {L"画面帧率", L"Frame Rate"},
                                                  {L"全屏显示", L"Fullscreen"},
                                                  {L"按键绑定", L"Controls"},
                                                  {L"返回", L"Back"}};
    static constexpr Text expl[option::Count] = {
        {L"左右切换语言，立即生效并记住选择", L"Left / Right to switch. Your choice is saved."},
        {L"包括海浪、警示声和动作音效", L"Adjust waves, warnings and action sounds."},
        {L"调整场景亮度，菜单文字不受影响", L"Changes scene brightness only."},
        {L"增加体力和敲铃范围，延长预警。不计最佳时间", L"More health, range and warning time. No records."},
        {L"同时控制受击闪光和画面震动", L"Also controls the flash when you take a hit."},
        {L"只累计实际游玩时间。异潮会始终显示", L"Counts play time. Always on in Undertow."},
        {L"物理更新始终保持每秒 120 次", L"Physics always runs at 120 Hz."},
        {L"也可使用 Alt + 回车切换", L"Alt + Enter also toggles fullscreen."},
        {L"设置键盘、鼠标和手柄的游戏按键", L"Edit keyboard, mouse and controller bindings."},
        {L"设置会自动保存", L"Settings are saved automatically."}};
    const int values[option::Count] = {0,       o.volume, o.brightness, o.assist, o.shake,
                                       o.clock, o.fps120, o.fullscreen, 0,        0};
    for (int i = 0; i < option::Count; ++i) {
        int v = option::Top + 2 + i * option::Height;
        bool active = g.cursor == i;
        Ink ink = active ? Gold : Bone;
        if (active)
            selection(c, 90, v - 2, 298, option::Height);
        c.text(110, v - 1, g.tr(names[i]), ink, 14, L, i == option::LanguageRow || g.english() ? 0 : 1);
        if (i == option::Volume || i == option::Brightness) {
            int count = i == option::Volume ? 10 : 5;
            int value = i == option::Volume ? o.volume : o.brightness + 1;
            int start = 359 - count * 11;
            for (int j = 0; j < count; ++j)
                c.rect(start + j * 11, v + 4, 8, 6, j < value ? ink : Rule);
        } else if (i == option::Controls) {
            c.text(356, v - 1, g.tr(L"编辑", L"Edit"), ink, 14, R);
            c.micro(369, v + 5, ">", Gold);
        } else if (i != option::Return) {
            const wchar_t* value = i == option::LanguageRow ? g.tr(L"简体中文", L"English")
                                   : i == option::FrameRate ? (o.fps120 ? L"120 FPS" : L"60 FPS")
                                   : values[i]              ? g.tr(L"开启", L"On")
                                                            : g.tr(L"关闭", L"Off");
            c.text(356, v - 1, value, ink, 14, R);
        }
        if (active && i < option::Controls) {
            c.micro(225, v + 5, "<", Gold);
            c.micro(369, v + 5, ">", Gold);
        }
    }
    rule(c, 91, 218, 298);
    c.text(240, 225, g.tr(expl[g.cursor]), Dim, 12, C);
    c.micro(240, 245, g.pad ? "D-PAD   /   B" : "W S   /   A D   /   ESC", Subtle, C, 2);
}
void Renderer::atlas(const Game& g) {
    auto& c = image;
    fog(c, 194);
    panel(c, 10, 8, 460, 254);
    const auto& r = g.world[g.cursor];
    titleText(c, 27, 18, g.tr(L"雾汀全图", L"Wuting Map"), "WUTING   /   03.17", 426);
    auto xy = [](const Room& room) -> Point { return {240 + room.col * 38, 125 + room.row * 18}; };
    const auto& a = g.run();
    for (auto& u : g.world.rooms)
        if (a.visited & bit(u.id)) {
            Point q = xy(u);
            for (int k = 0; k < 4; k++) {
                auto& e = u.exits[k];
                if (e.target < 0)
                    continue;
                Point b = xy(g.world[e.target]);
                bool seen = (a.visited & bit(e.target)) != 0;
                bool open =
                    (e.need & ~(a.flags | ((a.solved & bit(u.id)) ? uint32_t(Solved | Defeated) : 0u))) == 0;
                Ink line = !open ? 0xb9523c : seen ? 0x528b83 : 0x72817a;
                if (seen) {
                    c.line(q.x, q.y, b.x, b.y, line);
                } else {
                    int x = q.x + (b.x - q.x) * 7 / 10, y = q.y + (b.y - q.y) * 7 / 10;
                    c.line(q.x, q.y, x, y, line);
                    if (open)
                        diamond(c, x, y, 2, Gold);
                    else
                        c.rect(x - 1, y - 1, 3, 3, Blood);
                }
            }
        }
    for (auto& u : g.world.rooms)
        if (a.visited & bit(u.id)) {
            Point q = xy(u);
            auto& pal = palette(u.zone);
            Ink border = g.cursor == u.id ? Gold : pal.fern;
            bool current = u.id == g.room().id;
            c.rect(q.x - 13, q.y - 6, 27, 13, tint(Panel, pal.fern, current ? 155 : 58));
            c.box(q.x - 13, q.y - 6, 27, 13, border);
            if (g.cursor == u.id)
                c.box(q.x - 15, q.y - 8, 31, 17, 0x9b7543);
            if (a.phones & bit(u.id))
                art::symbol(c, q.x - 6, q.y, 3, Ice);
            if (current)
                art::symbol(c, q.x + 3, q.y, 7, Pearl);
            if (u.boss && !(a.solved & bit(u.id)))
                c.micro(q.x - 8, q.y - 2, "!", Blood);
            for (auto& it : u.items) {
                if (g.taken(it))
                    continue;
                if (it.type == Object::Memory)
                    diamond(c, q.x + 8, q.y, 2, Gold);
                if (it.type == Object::Bell)
                    art::symbol(c, q.x + 7, q.y, 0, Gold);
                if (it.type == Object::Boot || it.type == Object::Lung)
                    c.dot(q.x + 8, q.y, Gold);
            }
        }
    rule(c, 27, 191, 426);
    c.text(27, 197, g.tr(r.name), Pearl, 14);
    c.text(g.english() ? 155 : 133, 199, g.tr(ZoneNames[int(r.zone)]), Dim);
    wchar_t str[96];
    counters(str, 96, g.tr(L"房间 %02d / %02d    遗物 %02d / 12", L"Rooms %02d/%02d    Relics %02d/12"),
             bits(a.visited), g.totalRooms(), bits(a.relics));
    c.text(452, 199, str, Gold, 12, R);
    c.text(27, 218, g.tr(L"当前目标", L"Goal"), Teal);
    c.text(g.english() ? 68 : 91, 218, g.tr(g.task()), Bone);
    if (a.seed) {
        char seed[20];
        counters(seed, sizeof seed, "#%06u", a.seed);
        c.micro(449, 222, seed, Gold, R);
    }
    c.text(27, 239,
           g.pad ? g.tr(L"方向键 选房间    A 定位    RB 日志    B 关闭",
                        L"D-pad Browse   A Locate   RB Log   B Close")
                 : g.tr(L"方向键 选房间    E 定位    Tab 日志    M 关闭",
                        L"Arrows Browse   E Locate   Tab Log   M Close"),
           Dim);
    art::symbol(c, 343, 244, 3, Ice);
    c.text(352, 239, g.tr(L"电话", L"Phone"), Dim);
    diamond(c, 391, 244, 3, Gold);
    c.text(399, 239, g.tr(L"遗物", L"Relic"), Dim);
    art::symbol(c, 436, 244, 7, Pearl);
}
void Renderer::book(const Game& g) {
    auto& c = image;
    fog(c, 192);
    panel(c, 18, 12, 444, 246);
    titleText(c, 37, 26, g.tr(L"潜水日志", L"Dive Log"), g.tab ? "STORY  /  02" : "RELICS  /  01", 406);
    c.text(46, 60, g.tr(L"遗物", L"Relics"), g.tab ? Dim : Gold, 14);
    c.text(117, 60, g.tr(L"留声", L"Voices"), g.tab ? Gold : Dim, 14);
    c.micro(92, 64, "/", Subtle);
    c.text(444, 60, g.tr(L"左右切换    上下翻阅", L"Left / Right  Tabs     Up / Down  Browse"), Dim, 12, R);
    bool known = true;
    Line body{};
    int count = g.tab ? 5 : MemoryCount;
    int offset = clampi(g.cursor - 3, 0, std::max(0, count - 7));
    for (int i = offset; i < std::min(count, offset + 7); i++) {
        int v = 86 + 18 * (i - offset);
        bool opened = g.tab
                          ? (!i || (i == 4 ? (g.run().visited & bit(39)) != 0 : g.has(uint32_t(West) << (i - 1))))
                          : (g.run().relics & bit(i)) != 0;
        const wchar_t* str =
            opened ? (g.tr(g.tab ? StoryTitles[i] : Memories[i].who)) : g.tr(L"未拾取", L"Missing");
        if (g.tab && !opened)
            str = g.tr(L"未听见", L"Unheard");
        if (i == g.cursor) {
            selection(c, 36, v - 3, 154, 17);
            known = opened;
            if (opened)
                body = g.tab ? recalledStory(i).pages[0] : Memories[i];
        }
        char number[8];
        counters(number, sizeof number, "%02d", i + 1);
        c.micro(56, v + 4, number, i == g.cursor ? Gold : Subtle);
        c.text(78, v, str, i == g.cursor ? Gold : opened ? Bone : Subtle);
    }
    c.v(199, 84, 129, Rule);
    int center = 323;
    art::symbol(c, center, 94, g.tab ? 0 : 4, known ? Gold : Dim);
    diamond(c, center, 94, 12, known ? Edge : Rule);
    c.text(center, 114, known ? g.tr(body.who) : g.tr(L"水下只剩杂音", L"Only Static"), known ? Pearl : Dim, 14,
           C);
    if (known) {
        int top = 137;
        WrappedText lines;
        lines.append(g.tr(body.a), 12, 217);
        lines.append(g.tr(body.b), 12, 217);
        for (int j = 0; j < lines.count; ++j) {
            c.text(215, top, lines.lines[j], Bone);
            top += 15;
        }
        if (g.tab)
            c.text(center, 206,
                   g.pad ? g.tr(L"A  回听记录", L"A  Play recording") : g.tr(L"E  回听记录", L"E  Play recording"),
                   Gold, 12, C);
    } else if (!g.tab) {
        int id = Relics[g.cursor];
        bool seen = (g.run().visited & bit(id)) != 0;
        c.text(center, 148, g.tr(L"最后出现的地方", L"Last seen in"), Subtle, 12, C);
        c.text(center, 171, seen ? g.tr(g.world[id].name) : g.tr(ZoneNames[int(g.world[id].zone)]), Dim, 14, C);
    }
    rule(c, 37, 222, 406);
    wchar_t status[128];
    counters(status, 128,
             g.tr(L"遗物 %d / 12     大钟 %d / 3     敲铃 %u 次     失足 %u 次",
                  L"Relics %d/12     Bells %d/3     Rings %u     Deaths %u"),
             bits(g.run().relics), bits(g.run().flags & Bells), g.run().rings, g.run().deaths);
    c.text(240, 231, status, Dim, 12, C);
}
void Renderer::dialog(const Game& g) {
    auto& c = image;
    const auto& l = g.script.pages[g.pageAt];
    bool end = g.mode == Mode::Ending;
    int y = end ? 174 : 166;
    if (!end) {
        c.wash(0, 0, W, H, Black, 49);
        panel(c, 20, y, 440, 94);
        c.h(34, y, 67, Gold);
    }
    c.text(40, y + 11, g.tr(l.who), Gold, 14, L, 1);
    char count[28];
    counters(count, sizeof count, "%02d / %02d", g.pageAt + 1, g.script.count);
    c.micro(438, y + 16, count, Subtle, R, 2);
    int bodySize = 14;
    if (std::max(measure(g.tr(l.a), 14), measure(g.tr(l.b), 14)) > 400)
        bodySize = 13;
    if (bodySize == 13 && std::max(measure(g.tr(l.a), 13), measure(g.tr(l.b), 13)) > 400)
        bodySize = 12;
    c.text(40, y + 32, g.tr(l.a), Bone, bodySize);
    c.text(40, y + 52, g.tr(l.b), Bone, bodySize);
    c.text(437, y + 75, g.pad ? g.tr(L"A  继续", L"A  Next") : g.tr(L"回车  继续", L"Enter  Next"), Dim, 12, R);
    if (!end)
        c.text(40, y + 75, g.pad ? g.tr(L"菜单键  略过", L"Menu  Skip") : g.tr(L"Esc  略过", L"Esc  Skip"),
               Subtle);
    c.micro(443 + ir(2 * std::sin(g.uiTime * 4)), y + 78, ">", Gold);
}

void bindingPage(Canvas& c, const Game& g) {
    using namespace bind;
    auto& e = g.editor;
    fog(c, 200);
    panel(c, 24, 4, 432, 262);
    c.text(41, 11, g.tr(L"按键绑定", L"Controls"), Pearl, 14, L, 1);
    c.micro(436, 16, "CONTROLS   /   03.17", Dim, R, 2);
    const wchar_t* captions[] = {g.tr(L"主键", L"Primary"), g.tr(L"备用键", L"Alternate"),
                                 g.tr(L"手柄", L"Gamepad")};
    c.text(50, 27, g.tr(L"游戏动作", L"Gameplay"), Dim);
    for (int i = 0; i < Columns; i++)
        c.text(X + Width * i + Width / 2, 27, captions[i], e.column == i ? Gold : Dim, 12, C);
    rule(c, 36, 41, 408);
    for (int i = 0; i < Rows; i++) {
        int y = Y + i * Height;
        bool selected = g.cursor == i;
        bool conflict = e.waiting && e.conflict == i && e.notice == Notice::Swap;
        if (selected)
            c.rect(38, y, 402, Height, 0x17303a);
        else if (i % 2)
            c.rect(38, y, 402, Height, 0x0b1b27);
        if (selected)
            diamond(c, 44, y + 7, 3, Gold);
        c.text(54, y, g.tr(actions[i].title), conflict ? Blood : selected ? Gold : Bone);
        for (int col = 0; col < Columns; col++) {
            auto code = g.bindings.keys[i][col];
            int x = X + col * Width;
            bool on = selected && e.column == col;
            const wchar_t* str = bind::name(code, col == Pad);
            if (on) {
                c.rect(x + 1, y, Width - 2, Height, e.waiting ? 0x6a352b : 0x635033);
                c.box(x + 1, y, Width - 2, Height, Gold);
                if (e.waiting)
                    str = e.notice == Notice::Swap ? bind::name(e.pending, col == Pad)
                                                   : g.tr(L"请按键", L"Press key");
            }
            c.text(x + Width / 2, y, str, on ? Pearl : code ? Bone : Edge, 12, C);
            if (col == 1 && code && !e.waiting)
                c.micro(x + Width - 12, y + 5, "X", on ? Gold : Subtle);
        }
    }
    rule(c, 36, 225, 408);
    auto controls = g.tr(L"方向键选格　回车改键　Del 清除备用键　Esc 返回",
                         L"Arrows select   Enter bind   Del clear alternate   Esc back");
    if (g.pad)
        controls = g.tr(L"十字键选格　A 改键　B 返回", L"D-pad select    A bind    B back");
    for (int i = 0; i < 2; i++) {
        if (g.cursor == Reset + i)
            selection(c, 48 + 192 * i, Footer, 185, 16);
        c.text(144 + i * 192, Footer + 1,
               i ? (e.waiting ? g.tr(L"取消", L"Cancel") : g.tr(L"返回设置", L"Back to settings"))
                 : (e.waiting ? L"" : g.tr(L"恢复默认", L"Restore defaults")),
               (g.cursor == Reset + i || e.waiting) ? Gold : Dim, 12, C);
    }
    Ink status = Dim;
    if (e.reset) {
        controls = g.tr(L"再次确认恢复全部默认按键", L"Confirm again to reset all bindings.");
        status = Gold;
    } else if (e.waiting) {
        controls = e.column == Pad
                       ? g.tr(L"按下手柄键，菜单键取消", L"Press a gamepad button. Menu cancels.")
                       : g.tr(L"按键盘或鼠标键，Esc 取消", L"Press a key or mouse button. Esc cancels.");
        status = Ice;
        if (e.notice == Notice::Swap) {
            const auto* warning = g.tr(L"再按一次，与以下动作交换", L"Press again to swap with");
            const auto* other = g.tr(actions[e.conflict].title);
            const int split = 240 + (measure(warning) - measure(other)) / 2;
            c.text(split - 4, 248, warning, Gold, 12, R);
            c.text(split + 4, 248, other, Blood);
            return;
        }
        if (e.notice == Notice::Invalid)
            controls = g.tr(L"此键不可用，请换一个或按 Esc 取消", L"Unsupported key. Try another or press Esc.");
        if (e.notice == Notice::Device)
            controls =
                g.tr(L"请使用所选设备，Esc 或手柄菜单键取消", L"Use the selected device. Esc or Menu cancels.");
        if (e.notice == Notice::NeedKey)
            controls = g.tr(L"不能移走唯一按键，请用未占用的键或在主键列交换",
                            L"Keep a primary key. Choose a free key or swap primary keys.");
    } else if (g.controlsFailed) {
        status = Blood;
        controls = g.tr(L"保存失败，仅本次生效", L"Could not save. Changes apply to this session only.");
    } else if (e.notice != Notice::None) {
        status = Ice;
        controls = e.notice == Notice::Default ? g.tr(L"已恢复默认按键", L"Defaults restored")
                                               : g.tr(L"按键已更新", L"Bindings updated");
    }
    c.text(240, 248, controls, status, 12, C);
}
void Renderer::overlays(const Game& g) {
    auto& c = image;
    switch (g.mode) {
    case Mode::Title:
    case Mode::About:
    case Mode::Continue:
    case Mode::Pause:
    case Mode::Confirm:
    case Mode::Seed:
        menu(g);
        break;
    case Mode::Map:
        atlas(g);
        break;
    case Mode::Bindings:
        bindingPage(c, g);
        break;
    case Mode::Options:
        options(g);
        break;
    case Mode::Journal:
        book(g);
        break;
    case Mode::Ending:
    case Mode::Talk:
        dialog(g);
        break;
    case Mode::Phone: {
        fog(c, 165);
        panel(c, 89, 15, 302, 238);
        titleText(c, 108, 27, g.tr(L"沿线电话", L"Phone Line"), "CONNECTED", 264);
        int n = g.phoneCount();
        for (int i = 0; i < n; i++) {
            int id = g.phone(i), y = 58 + i * 16;
            bool selected = g.cursor == i;
            if (selected)
                selection(c, 108, y - 3, 264, 18);
            c.text(133, y, g.tr(g.world[id].name), selected ? Gold : Bone, 12, L, g.english() ? 0 : 1);
            c.text(361, y,
                   g.room().id == id            ? g.tr(L"当前位置", L"You are here")
                   : id == 41 && !g.has(Letter) ? g.tr(L"新线路", L"New line")
                                                : g.tr(ZoneNames[int(g.world[id].zone)]),
                   Dim, 12, R);
        }
        if (n == 1)
            c.text(240, 116,
                   g.tr(L"进入其他电话所在的房间即可开通新线路", L"Visit a room with a phone to add it here."),
                   Dim, 12, C);
        rule(c, 106, 208, 268);
        c.text(240, 218,
               g.pad ? g.tr(L"A 传送     B 挂断", L"A  Travel      B  Hang up")
                     : g.tr(L"回车 传送     Esc 挂断", L"Enter  Travel      Esc  Hang up"),
               Bone, 12, C);
        c.text(240, 235, g.tr(L"已恢复体力并记录位置", L"Health restored. Position saved."), Teal, 12, C);
        break;
    }
    case Mode::Manual: {
        if (g.cursor == 3) {
            fog(c, 134);
            dialog(g);
            break;
        }
        fog(c);
        panel(c, 42, 23, 396, 224);
        titleText(c, 64, 39, g.tr(L"操作手册", L"Field Guide"),
                  g.cursor == 0   ? "01  /  INPUT"
                  : g.cursor == 1 ? "02  /  SONAR"
                                  : "03  /  LOG",
                  352);
        if (g.cursor == 0) {
            for (int i = 0; i < bind::Rows; i++) {
                int x = i < 7 ? 64 : 242, y = 69 + (i % 7) * 19;
                c.text(x, y, g.tr(bind::actions[i].title), Dim);
                c.text(x + 160, y, g.button(bind::actions[i].key), Gold, 12, R);
            }
            c.text(242, 183, g.tr(L"下＋跳可穿过薄台", L"Down + Jump to drop"), Teal);
            rule(c, 64, 210, 352);
            c.text(240, 221,
                   g.pad ? g.tr(L"左右 翻页    B 返回", L"Left / Right  Page    B  Back")
                         : g.tr(L"左右 翻页    Esc 返回", L"Left / Right  Page    Esc  Back"),
                   Dim, 12, C);
            break;
        }
        static constexpr Text help[2][6] = {
            {Text{L"敲铃可令微光虚线暂时显形，重复敲铃可续时。",
                  L"Ring to reveal faint paths. Ring again to keep them solid."},
             Text{L"体力下方的青线表示剩余时间，金线表示冷却。",
                  L"Blue shows time left. Gold shows bell cooldown."},
             Text{L"靠近亮起的铜铃桩再敲铃。头顶符号会提示进度。",
                  L"Ring next to lit posts. Marks above show your progress."},
             Text{L"循声的怪物只扑向响铃时的位置。别原地停留。",
                  L"Listeners attack the place you rang. Keep moving."},
             Text{L"红色轨迹表示袭击即将到来，尖刺和海水也很危险。",
                  L"Red marks warn of danger. Avoid thorns and deep water."},
             Text{L"潮行靴能短暂避开伤害。冲刺和二段跳落地后恢复。",
                  L"Dash to dodge. Land to refresh your air dash and jump."}},
            {Text{L"每到一个房间，游戏会记住入口和已完成的机关。",
                  L"Saves keep each room entrance and solved puzzles."},
             Text{L"电话会恢复体力，也能传送到其他已开通的电话。",
                  L"Phones heal you and take you to other phones."},
             Text{L"遗物藏在金色菱形光点中，每四件增加一点体力。",
                  L"Gold diamonds mark relics. Four relics add a heart."},
             Text{L"地图显示当前目标。日志里可以查找遗物线索。",
                  L"The map shows your goal. Check the log for relic clues."},
             Text{L"设置里可打开辅助潜水。该次旅程不记最佳时间。",
                  L"Dive Assist is in Settings. Assisted runs set no records."},
             Text{L"看完结局仍可继续原存档，回去寻找未解的谜。",
                  L"Continue after an ending to uncover more secrets."}},
        };
        for (int i = 0; i < 6; i++) {
            diamond(c, 70, 81 + i * 22, 2, i % 2 ? Edge : Gold);
            c.text(84, 75 + i * 22, g.tr(help[g.cursor - 1][i]), Bone);
        }
        rule(c, 64, 210, 352);
        c.text(240, 221,
               g.pad ? g.tr(L"左右 翻页       B 返回", L"Left / Right  Page       B  Back")
                     : g.tr(L"左右 翻页       Esc 返回", L"Left / Right  Page       Esc  Back"),
               Dim, 12, C);
        break;
    }
    case Mode::Dying: {
        int alpha = ir(clampf(g.modeTime * 2.1f, 0, 1) * 222);
        c.wash(0, 0, W, H, 0x020712, alpha);
        for (int i = 0; i < 19; i++) {
            int r = int((g.modeTime * 48 + 31 * i));
            c.ring(ir(g.p.x) + ir(13 * std::sin(i * 8.f)), ir(g.p.y) - r % 187, 2 + i % 4, 3 + i % 3, Teal, 99);
        }
        c.text(240, 110, g.tr(L"水灌了进来", L"Water floods in"), Pearl, 18, C, 3, alpha);
        c.text(240, 148, g.tr(L"正在返回本室入口", L"Returning to the room entrance"), Dim, 12, C, 1, alpha);
        break;
    }
    case Mode::Archive: {
        fog(c);
        panel(c, 60, 23, 360, 224);
        titleText(c, 81, 39, g.tr(L"潮汐档案", L"Archives"), g.tab ? "<  UNDERTOW  >" : "<  STORY  >", 318);
        wchar_t text[92];
        counters(text, 92,
                 g.tr(L"结局 %d / 3      遗物 %d / 12       返航 %u 次",
                      L"Endings %d/3      Relics %d/12       Returns %u"),
                 bits(g.data.endings), bits(g.data.relics), g.data.wins);
        c.text(240, 72, text, Dim, 12, C);
        for (int i = 0; i < 4; i++) {
            int top = 96 + i * 23;
            bool known = i == 3 ? g.data.post != 0 : (g.data.endings & bit(i)) != 0;
            if (g.cursor == i)
                selection(c, 86, top - 4, 312, 24);
            c.text(111, top, known ? g.tr(EndingNames[i]) : g.tr(L"尚未解锁", L"Locked"),
                   g.cursor == i ? Gold
                   : known       ? Bone
                                 : Subtle,
                   14, L, g.english() ? 0 : 1);
            if (i == 3) {
                c.text(378, top + 2,
                       known ? g.tr(L"番外来信", L"Epilogue") : g.tr(L"通关后沿线电话", L"Call after an ending"),
                       Dim, 12, R);
            } else if (known) {
                char num[32];
                uint64_t ticks = g.data.records[g.tab][i];
                if (ticks)
                    clockText(num, sizeof num, ticks);
                else
                    counters(num, sizeof num, "--:--:--");
                c.micro(378, top + 5, num, Bone, R);
                if (g.tab && g.data.bestSeeds[i]) {
                    counters(num, sizeof num, "#%06u", g.data.bestSeeds[i]);
                    c.micro(295, top + 5, num, Dim, R);
                }
            }
        }
        c.text(240, 193,
               g.tab ? (g.pad ? g.tr(L"异潮最佳时间　左右切换　Y 使用纪录潮号",
                                     L"Best times    Left / Right  Mode    Y  Use best seed")
                              : g.tr(L"异潮最佳时间　左右切换　Shift 使用纪录潮号",
                                     L"Best times    Left / Right  Mode    Shift  Use best seed"))
                     : g.tr(L"故事最佳时间　左右切换模式　确定键回看结局",
                            L"Left / Right  Mode    Confirm to replay an ending"),
               Dim, 12, C);
        nav(c, g, 222, true);
        break;
    }
    case Mode::Credits: {
        fog(c, 193);
        panel(c, 62, 18, 356, 235);
        c.micro(240, 36, g.ending == 3 ? "SUNKEN BELL   /   LETTER" : "SUNKEN BELL   /   END", Amber, C, 3);
        c.text(240, 55, g.tr(EndingNames[g.ending]), Pearl, 24, C, g.english() ? 1 : 3);
        rule(c, 104, 94, 272);
        char num[32];
        clockText(num, sizeof num, g.run().ticks);
        c.micro(240, 110, num, Gold, C, 2, 2);
        wchar_t text[100];
        counters(text, 100,
                 g.tr(L"遗物 %d / 12      敲铃 %u      死亡 %u", L"Relics %d/12      Rings %u      Deaths %u"),
                 bits(g.run().relics), g.run().rings, g.run().deaths);
        c.text(240, 136, text, Bone, 12, C);
        c.text(240, 158,
               g.freshRecord      ? g.tr(L"新的最佳时间", L"New best time")
               : g.run().assisted ? g.tr(L"辅助潜水已开启", L"Dive Assist enabled")
                                  : g.tr(L"本次航行已记入档案", L"Dive logged in the archives"),
               Teal, 12, C);
        c.text(240, 184,
               g.has(Letter) ? g.tr(L"谢谢你听到最后。原存档可以继续探索。",
                                    L"Thank you for listening. You can keep exploring.")
                             : g.tr(L"继续游戏，在电话中选择「夜间投递」进入番外。",
                                    L"Continue and call Night Mail to play the epilogue."),
               Dim, 12, C);
        rule(c, 104, 207, 272);
        c.text(240, 221,
               g.pad ? g.tr(L"A  返回标题", L"A  Title screen") : g.tr(L"回车  返回标题", L"Enter  Title screen"),
               Gold, 12, C);
        break;
    }
    default:
        break;
    }
    if (g.saveFailed || g.languageSaveFailed) {
        c.rect(77, 1, 326, 16, Black);
        c.text(
            240, 2,
            g.languageSaveFailed
                ? g.tr(L"语言设置保存失败，请检查目录权限", L"Could not save language. Check folder permissions.")
                : g.tr(L"存档写入失败，请检查本地存储权限", L"Save failed. Check folder permissions."),
            Blood, 12, C);
    }
}
} // namespace tide
