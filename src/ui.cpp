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
void nav(Canvas& c, const Game& g, int y, const wchar_t* a = L"选择", const wchar_t* b = L"确定") {
    int x = 133;
    key(c, x, y, g.pad ? "D-PAD" : "W S", Dim);
    c.text(x + (g.pad ? 43 : 30), y - 1, a, Dim);
    key(c, 224, y, g.pad ? "A" : "E", Gold);
    c.text(243, y - 1, b, Bone);
    key(c, 300, y, g.pad ? "B" : "ESC", Dim);
    c.text(g.pad ? 318 : 330, y - 1, L"返回", Dim);
}
const wchar_t* choices[] = {L"继续下潜", L"新的故事", L"异潮挑战", L"潮汐档案",
                            L"游戏设置", L"关于作者", L"退出游戏"};
const wchar_t* pauseItems[] = {L"继续下潜", L"查看地图", L"潜水日志", L"操作手册",
                               L"本室重试", L"游戏设置", L"返回标题"};
} // namespace
void Renderer::titleLogo() {
    auto& c = image;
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
            c.text(active ? 91 : 86, y, choices[i], text, 14, L, 3);
        }
        c.micro(17, 254, "V0.1.0", 0x62777a);
        c.micro(460, 254, "03 : 17", 0x76a099, R, 2);
        c.text(78, 246, g.pad ? L"十字键  选择     A  确定" : L"↑ ↓  选择     回车  确定", 0x92a3a2);
        break;
    }
    case Mode::About: {
        // A return-address slip with a perforated stamp and a round postmark.
        fog(c, 135);
        constexpr Ink paper = 0xe2c798, ink = 0x241d24, sepia = 0x7e5039, redInk = 0xa13927;
        c.wash(61, 34, 366, 191, Black, 176);
        c.grad(56, 29, 368, 190, 0xedd9ad, 0xc8a776);
        c.rect(61, 34, 358, 180, paper);
        c.box(63, 36, 354, 176, 0xaa8555);
        for (int i = 0; i < 33; i++) {
            int x = 62 + i * 11;
            c.line(x, 29, x + 3, 31, (i % 2) ? redInk : 0x355052);
            c.line(x, 216, x + 3, 218, (i % 2) ? redInk : 0x355052);
        }
        Dice rng{22822};
        c.speck(57, 29, 366, 189, 6, rng);
        c.text(84, 51, L"关于作者", redInk, 14, L, 2);
        c.micro(164, 56, "/   RETURN ADDRESS", sepia, L, 1);
        c.text(81, 76, Creator, ink, 24, L, 2);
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
        c.text(328, 81, L"雾汀", 0x76372b, 12, C);
        rule(c, 81, 114, 318, 0x9d764a);
        for (int i = 0; i < 2; i++) {
            int top = 126 + 32 * i;
            bool on = g.cursor == i;
            Ink col = on ? Pearl : ink;
            if (on) {
                c.rect(79, top - 2, 321, 27, 0x263b3f);
                c.h(79, top - 2, 3, redInk);
            }
            c.text(93, top + 3, i ? L"网页" : L"邮箱", on ? Gold : sepia, 14, L, 2);
            c.text(154, top + 1, Contacts[i], col, 16);
            if (on) {
                c.box(375, top + 5, 8, 9, Dim);
                c.rect(378, top + 8, 8, 9, 0x263b3f);
                c.box(378, top + 8, 8, 9, Gold);
            }
        }
        if (g.copyStatus && g.modeTime < 2.2f) {
            const wchar_t* state = g.copyStatus < 0 ? L"剪贴板正忙，请重试"
                                   : g.cursor       ? L"已复制网址"
                                                    : L"已复制邮箱地址";
            c.text(240, 193, state, redInk, 12, C);
        } else
            c.micro(240, 197, "WUTING    /    SUNKEN BELL", sepia, C, 2);
        c.text(240, 237, g.pad ? L"方向键  选择      A  复制      B  返回" : L"点击或回车复制           Esc  返回",
               Bone, 12, C);
        break;
    }
    case Mode::Pause: {
        fog(c, 171);
        panel(c, 121, 20, 238, 227);
        titleText(c, 142, 33, L"暂停", "PAUSED", 196);
        for (int i = 0; i < 7; i++) {
            int y = 64 + i * 21;
            if (g.cursor == i)
                selection(c, 160, y - 2, 172, 19);
            c.text(199, y, pauseItems[i], g.cursor == i ? Gold : Bone, 14, L, 3);
        }
        rule(c, 142, 215, 196);
        c.text(240, 224,
               g.cursor == 4   ? L"恢复体力，重置本室未完成的机关"
               : g.cursor == 6 ? L"保存进度并返回标题"
                               : L"已收集的物件会自动保存",
               Dim, 12, C);
        break;
    }
    case Mode::Continue: {
        fog(c);
        panel(c, 70, 39, 340, 193);
        titleText(c, 91, 54, L"继续下潜", "DIVE LOG", 298);
        for (int i = 0; i < 2; i++) {
            auto& r = g.data.runs[i];
            int y = 92 + i * 48;
            bool on = g.cursor == i;
            if (on)
                selection(c, 91, y - 6, 304, 43);
            c.text(117, y, i ? L"异潮挑战" : L"故事模式", on ? Gold : Bone, 14, L, 1);
            c.text(235, y, g.world[r.room].name, on ? Pearl : Dim, 14);
            wchar_t info[90];
            counters(info, 90, L"大钟 %d / 3    遗物 %d / 12    房间 %d / %d", bits(r.flags & Bells),
                     bits(r.relics), bits(r.visited), (r.flags & Post) ? RoomCount : MainRooms);
            c.text(117, y + 18, info, Dim);
        }
        nav(c, g, 204);
        break;
    }
    case Mode::Seed: {
        fog(c);
        panel(c, 62, 26, 356, 218);
        titleText(c, 82, 41, L"异潮挑战", "UNDERTOW", 316);
        note(c, 82, 74, 316, L"同一潮号会重现同一组地形、敌人和铃桩顺序");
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
               g.pad ? L"左右移位    上下改数    Y 随机    X 今日"
                     : L"左右移位    上下改数    Shift 随机    J 今日",
               Bone, 12, C);
        note(c, 82, 178, 316, L"使用独立存档。潮号 000000 会改为 000001");
        rule(c, 82, 200, 316);
        c.text(240, 213, g.pad ? L"A 开始潜水       B 返回" : L"回车 开始潜水       Esc 返回", Gold, 12, C);
        break;
    }
    case Mode::Confirm: {
        fog(c, 176);
        panel(c, 70, 79, 340, 113);
        const wchar_t *heading = L"", *body = L"";
        switch (g.question) {
        case Question::Replace:
            heading = g.selectedSlot ? L"重新开始异潮挑战？" : L"重新开始故事？";
            body = L"这将替换该模式的当前进度。已解锁的结局会保留。";
            break;
        case Question::ToTitle:
            heading = L"返回标题？";
            body = L"下次继续时，将从这间房的入口出发。";
            break;
        case Question::Exit:
            heading = L"退出《沉铃》？";
            body = L"沿线的灯会为你留着。";
            break;
        case Question::Sever:
            heading = L"剪断海缆？";
            body = L"从此，雾汀再也无法和岸上通话。";
            break;
        case Question::Signal:
            heading = L"接通广播？";
            body = L"沿海的所有人都能听见她的声音。";
            break;
        case Question::Recall:
            heading = L"带她一起回家？";
            body = L"掌心传来熟悉的敲击。一下，又一下。";
            break;
        }
        c.text(240, 94, heading, Pearl, 16, C, 1);
        c.text(240, 123, body, Dim, 12, C);
        for (int i = 0; i < 2; i++) {
            int x = 177 + 100 * i;
            if (g.cursor == i)
                selection(c, x - 22, 151, 96, 22);
            c.text(x, 154, i ? L"取消" : L"确定", g.cursor == i ? Gold : Bone, 14, L, 3);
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
        c.text(240, 7, BossNames[g.room().boss], 0xffc190, 14, C, 2);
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
        c.text(240, 10, g.room().name, Pearl, 14, C, 2, alpha);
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
        const wchar_t* info = imprint ? L"留下残影" : ready ? L"敲铃" : L"";
        if (!ready) {
            if (target.item)
                info = (g.taken(*target.item) && target.item->type == Object::Bell)
                           ? L"回听"
                           : ItemNames[int(target.item->type)];
            else {
                auto& d = g.room().exits[target.door];
                info = !g.open(d) ? L"查看门锁" : target.door == 2 ? L"上行" : L"下行";
            }
        }
        int width = measure(info) + 27;
        int u = clampi(ir(g.p.x) - width / 2, 5, W - width - 4), v = std::max(36, ir(g.p.y) - 50 - 8);
        c.wash(u, v, width, 17, Black, 215);
        key(c, u + 3, v + 3, ready ? (g.pad ? "X" : "J") : (g.pad ? "B" : "E"), Gold);
        c.text(u + 21, v + 2, info, Pearl);
    }
    if (g.toastTime > 0 || g.hintTime > 0 || g.retryTime > .12f) {
        const wchar_t* msg = g.retryTime > .12f ? L"继续按住以重试本房间" : g.toastTime > 0 ? g.toast : g.hint;
        c.wash(0, 249, W, 21, Black, 215);
        if (g.hintTime > 0 && !g.toastTime && g.retryTime <= .12f) {
            switch (g.room().id) {
            case 0:
                msg = g.pad ? L"摇杆移动    A 跳跃    长按跳得更远    B 调查"
                            : L"A / D 移动    空格跳跃    长按跳得更远    E 调查";
                break;
            case 1:
                msg = g.pad ? L"X 敲铃显出暗路，B 调查或乘升降机" : L"J 敲铃显出暗路，E 调查或乘升降机";
                break;
            case 2:
                msg = g.pad ? L"向西去温室，向东去机房。视图键打开地图" : L"向西去温室，向东去机房。按 M 打开地图";
                break;
            case 7:
                msg = g.pad ? L"跳至半空时按 Y 冲刺，越过断梁" : L"跳至半空时按 Shift 冲刺，越过断梁";
                break;
            case 6:
                if (g.has(Boot))
                    msg = g.pad ? L"朝面向的方向按 Y 冲刺" : L"按 Shift 或 K，朝面向的方向冲刺";
                break;
            }
        }
        c.text(240, 253, msg, g.toastTime > 0 ? Gold : Bone, 12, C);
        if (g.retryTime > .12f)
            c.h(160, 268, ir(g.retryTime / .72f * 160), Gold);
    } else if (g.room().id <= 2 || (g.room().id == 7 && !g.cleared()) || g.room().id == 17) {
        c.wash(0, 249, W, 21, Black, 194);
        c.text(240, 253,
               g.pad ? L"摇杆 移动   A 跳跃   X 敲铃   Y 冲刺   B 交互   视图 地图"
                     : (g.has(Boot) ? L"A D 移动    空格 跳跃    J 敲铃    Shift 冲刺    E 交互    M 地图"
                                    : L"A D 移动    空格 跳跃    J 敲铃    E 交互    M 地图    Esc 暂停"),
               Bone, 12, C);
    }
    if (g.saveLight > .1f && !g.saveFailed) {
        c.dot(469, 240, Ice);
        diamond(c, 469, 240, 3, Teal);
    }
}

void Renderer::options(const Game& g) {
    auto& c = image;
    auto& o = g.options();
    fog(c, g.cursor == 1 ? 74 : 171);
    panel(c, 70, 13, 340, 245);
    titleText(c, 91, 25, L"游戏设置", "OPTIONS", 298);
    const wchar_t* names[] = {L"声音",     L"亮度",     L"辅助潜水", L"画面震动",
                              L"显示计时", L"画面帧率", L"全屏显示", L"返回"};
    const wchar_t* expl[] = {L"包括海浪、警示声和动作音效",
                             L"调整场景亮度，菜单文字不受影响",
                             L"增加体力和敲铃范围，延长预警。不计最佳时间",
                             L"同时控制受击闪光和画面震动",
                             L"只累计实际游玩时间。异潮会始终显示",
                             L"物理更新始终保持每秒 120 次",
                             L"也可随时按 F11 切换",
                             L"设置会自动保存"};
    const int values[] = {o.volume, o.brightness, o.assist, o.shake, o.clock, o.fps120, o.fullscreen, 0};
    for (int i = 0; i < 8; i++) {
        int v = 56 + i * 20;
        bool active = g.cursor == i;
        Ink ink = active ? Gold : Bone;
        if (active)
            selection(c, 90, v - 2, 298, 18);
        c.text(113, v, names[i], ink, 14, L, 1);
        if (i < 2) {
            int count = i == 0 ? 10 : 5, value = i == 0 ? values[i] : values[i] + 1;
            int start = 359 - count * 11;
            for (int j = 0; j < count; j++)
                c.rect(start + 11 * j, v + 4, 8, 6, j < value ? ink : Rule);
        } else if (i < 7) {
            c.text(356, v, i == 5 ? (values[i] ? L"120 FPS" : L"60 FPS") : (values[i] ? L"开启" : L"关闭"), ink,
                   14, R);
        }
        if (active && i < 7) {
            c.micro(223, v + 5, "<", Gold);
            c.micro(369, v + 5, ">", Gold);
        }
    }
    rule(c, 91, 218, 298);
    c.text(240, 227, expl[g.cursor], Dim, 12, C);
    c.micro(240, 245, g.pad ? "D-PAD   /   B" : "W S   /   A D   /   ESC", Subtle, C, 2);
}
void Renderer::atlas(const Game& g) {
    auto& c = image;
    fog(c, 194);
    panel(c, 10, 8, 460, 254);
    const auto& r = g.world[g.cursor];
    titleText(c, 27, 18, L"雾汀全图", "WUTING   /   03.17", 426);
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
    c.text(27, 197, r.name, Pearl, 14);
    c.text(133, 199, ZoneNames[int(r.zone)], Dim);
    wchar_t str[96];
    counters(str, 96, L"房间 %02d / %02d    遗物 %02d / 12", bits(a.visited), g.totalRooms(), bits(a.relics));
    c.text(452, 199, str, Gold, 12, R);
    c.text(27, 218, L"当前目标", Teal);
    c.text(91, 218, g.task(), Bone);
    if (a.seed) {
        char seed[20];
        counters(seed, sizeof seed, "#%06u", a.seed);
        c.micro(449, 222, seed, Gold, R);
    }
    c.text(27, 239,
           g.pad ? L"方向键 选房间    A 定位    RB 日志    B 关闭"
                 : L"方向键 选房间    E 定位    Tab 日志    M 关闭",
           Dim);
    art::symbol(c, 343, 244, 3, Ice);
    c.text(352, 239, L"电话", Dim);
    diamond(c, 391, 244, 3, Gold);
    c.text(399, 239, L"遗物", Dim);
    art::symbol(c, 436, 244, 7, Pearl);
}
void Renderer::book(const Game& g) {
    auto& c = image;
    fog(c, 192);
    panel(c, 18, 12, 444, 246);
    titleText(c, 37, 26, L"潜水日志", g.tab ? "STORY  /  02" : "RELICS  /  01", 406);
    c.text(46, 60, L"遗物", g.tab ? Dim : Gold, 14);
    c.text(117, 60, L"留声", g.tab ? Gold : Dim, 14);
    c.micro(92, 64, "/", Subtle);
    c.text(444, 60, L"左右切换    上下翻阅", Dim, 12, R);
    bool known = true;
    Line body{};
    int count = g.tab ? 5 : MemoryCount;
    int offset = clampi(g.cursor - 3, 0, std::max(0, count - 7));
    for (int i = offset; i < std::min(count, offset + 7); i++) {
        int v = 86 + 18 * (i - offset);
        bool opened = g.tab
                          ? (!i || (i == 4 ? (g.run().visited & bit(39)) != 0 : g.has(uint32_t(West) << (i - 1))))
                          : (g.run().relics & bit(i)) != 0;
        const wchar_t* str = opened ? (g.tab ? StoryTitles[i] : Memories[i].who) : L"未拾取";
        if (g.tab && !opened)
            str = L"未听见";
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
    c.text(center, 114, known ? body.who : L"水下只剩杂音", known ? Pearl : Dim, 14, C);
    if (known) {
        int top = 139;
        for (auto str : {body.a, body.b}) {
            int n = int(std::wcslen(str));
            for (int j = 0; j < n; j += 18) {
                wchar_t buf[22]{};
                std::wmemcpy(buf, str + j, std::min(18, n - j));
                c.text(215, top, buf, Bone);
                top += 15;
            }
        }
        if (g.tab)
            c.text(center, 206, g.pad ? L"A  回听记录" : L"E  回听记录", Gold, 12, C);
    } else if (!g.tab) {
        int id = Relics[g.cursor];
        bool seen = (g.run().visited & bit(id)) != 0;
        c.text(center, 148, L"最后出现的地方", Subtle, 12, C);
        c.text(center, 171, seen ? g.world[id].name : ZoneNames[int(g.world[id].zone)], Dim, 14, C);
    }
    rule(c, 37, 222, 406);
    wchar_t status[128];
    counters(status, 128, L"遗物 %d / 12     大钟 %d / 3     敲铃 %u 次     失足 %u 次", bits(g.run().relics),
             bits(g.run().flags & Bells), g.run().rings, g.run().deaths);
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
    c.text(40, y + 11, l.who, Gold, 14, L, 1);
    char count[28];
    counters(count, sizeof count, "%02d / %02d", g.pageAt + 1, g.script.count);
    c.micro(438, y + 16, count, Subtle, R, 2);
    c.text(40, y + 34, l.a, Bone, 14);
    c.text(40, y + 54, l.b, Bone, 14);
    c.text(437, y + 75, g.pad ? L"A  继续" : L"回车  继续", Dim, 12, R);
    if (!end)
        c.text(40, y + 75, g.pad ? L"菜单键  略过" : L"Esc  略过", Subtle);
    c.micro(443 + ir(2 * std::sin(g.uiTime * 4)), y + 78, ">", Gold);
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
        titleText(c, 108, 27, L"沿线电话", "CONNECTED", 264);
        int n = g.phoneCount();
        for (int i = 0; i < n; i++) {
            int id = g.phone(i), y = 58 + i * 16;
            bool selected = g.cursor == i;
            if (selected)
                selection(c, 108, y - 3, 264, 18);
            c.text(133, y, g.world[id].name, selected ? Gold : Bone, 12, L, 1);
            c.text(361, y,
                   g.room().id == id            ? L"当前位置"
                   : id == 41 && !g.has(Letter) ? L"新线路"
                                                : ZoneNames[int(g.world[id].zone)],
                   Dim, 12, R);
        }
        if (n == 1)
            c.text(240, 116, L"进入其他电话所在的房间即可开通新线路", Dim, 12, C);
        rule(c, 106, 208, 268);
        c.text(240, 218, g.pad ? L"A 传送     B 挂断" : L"回车 传送     Esc 挂断", Bone, 12, C);
        c.text(240, 235, L"已恢复体力并记录位置", Teal, 12, C);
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
        titleText(c, 64, 39, L"操作手册",
                  g.cursor == 0   ? "01  /  INPUT"
                  : g.cursor == 1 ? "02  /  SONAR"
                                  : "03  /  LOG",
                  352);
        static const wchar_t* help[4][6] = {
            {L"A / D 或 ← →　移动        空格 / Z　跳跃", L"长按跳得更高。按住下再跳，可穿过薄平台。",
             L"J / X　敲铃        E / 回车　调查、乘升降机", L"Shift / K　冲刺        解锁浮鳔后可二段跳",
             L"M　地图   Tab　日志   Esc　暂停   F11　全屏", L"长按 R 重试本室。手柄接入后按任意键切换提示。"},
            {L"敲铃可令微光虚线暂时显形，重复敲铃可续时。", L"体力下方的青线表示剩余时间，金线表示冷却。",
             L"靠近亮起的铜铃桩再敲铃。头顶符号会提示进度。", L"循声的怪物只扑向响铃时的位置。别原地停留。",
             L"红色轨迹表示袭击即将到来，尖刺和海水也很危险。", L"潮行靴能短暂避开伤害。冲刺和二段跳落地后恢复。"},
            {L"每到一个房间，游戏会记住入口和已完成的机关。", L"电话会恢复体力，也能传送到其他已开通的电话。",
             L"遗物藏在金色菱形光点中，每四件增加一点体力。", L"地图显示当前目标。日志里可以查找遗物线索。",
             L"设置里可打开辅助潜水。该次旅程不记最佳时间。", L"看完结局仍可继续原存档，回去寻找未解的谜。"},
            {L"左摇杆 / 十字键　移动        A　跳跃或确认", L"长按跳得更高。按住下再跳，可穿过薄平台。",
             L"X　敲铃        B　调查、乘升降机或返回", L"Y / RT　冲刺        解锁浮鳔后可二段跳",
             L"视图键　地图    RB　日志    菜单键　暂停", L"按住 LB 重试本室。十字键选择，A 确认。"}};
        for (int i = 0; i < 6; i++) {
            diamond(c, 70, 81 + i * 22, 2, i % 2 ? Edge : Gold);
            c.text(84, 75 + i * 22, help[g.cursor == 0 && g.pad ? 3 : g.cursor][i], Bone);
        }
        rule(c, 64, 210, 352);
        c.text(240, 221, g.pad ? L"左右 翻页       B 返回" : L"左右 翻页       Esc 返回", Dim, 12, C);
        break;
    }
    case Mode::Dying: {
        int alpha = ir(clampf(g.modeTime * 2.1f, 0, 1) * 222);
        c.wash(0, 0, W, H, 0x020712, alpha);
        for (int i = 0; i < 19; i++) {
            int r = int((g.modeTime * 48 + 31 * i));
            c.ring(ir(g.p.x) + ir(13 * std::sin(i * 8.f)), ir(g.p.y) - r % 187, 2 + i % 4, 3 + i % 3, Teal, 99);
        }
        c.text(240, 110, L"水灌了进来", Pearl, 18, C, 3, alpha);
        c.text(240, 148, L"正在返回本室入口", Dim, 12, C, 1, alpha);
        break;
    }
    case Mode::Archive: {
        fog(c);
        panel(c, 60, 23, 360, 224);
        titleText(c, 81, 39, L"潮汐档案", g.tab ? "<  UNDERTOW  >" : "<  STORY  >", 318);
        wchar_t text[92];
        counters(text, 92, L"结局 %d / 3      遗物 %d / 12       返航 %u 次", bits(g.data.endings),
                 bits(g.data.relics), g.data.wins);
        c.text(240, 72, text, Dim, 12, C);
        for (int i = 0; i < 4; i++) {
            int top = 96 + i * 23;
            bool known = i == 3 ? g.data.post != 0 : (g.data.endings & bit(i)) != 0;
            if (g.cursor == i)
                selection(c, 86, top - 4, 312, 24);
            c.text(111, top, known ? EndingNames[i] : L"尚未解锁",
                   g.cursor == i ? Gold
                   : known       ? Bone
                                 : Subtle,
                   14, L, 1);
            if (i == 3) {
                c.text(378, top + 2, known ? L"番外来信" : L"通关后沿线电话", Dim, 12, R);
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
               g.tab ? (g.pad ? L"异潮最佳时间　左右切换　Y 使用纪录潮号"
                              : L"异潮最佳时间　左右切换　Shift 使用纪录潮号")
                     : L"故事最佳时间　左右切换模式　确定键回看结局",
               Dim, 12, C);
        nav(c, g, 222, L"选择", L"回看");
        break;
    }
    case Mode::Credits: {
        fog(c, 193);
        panel(c, 62, 18, 356, 235);
        c.micro(240, 36, g.ending == 3 ? "SUNKEN BELL   /   LETTER" : "SUNKEN BELL   /   END", Amber, C, 3);
        c.text(240, 55, EndingNames[g.ending], Pearl, 24, C, 3);
        rule(c, 104, 94, 272);
        char num[32];
        clockText(num, sizeof num, g.run().ticks);
        c.micro(240, 110, num, Gold, C, 2, 2);
        wchar_t text[100];
        counters(text, 100, L"遗物 %d / 12      敲铃 %u      死亡 %u", bits(g.run().relics), g.run().rings,
                 g.run().deaths);
        c.text(240, 136, text, Bone, 12, C);
        c.text(240, 158,
               g.freshRecord      ? L"新的最佳时间"
               : g.run().assisted ? L"辅助潜水已开启"
                                  : L"本次航行已记入档案",
               Teal, 12, C);
        c.text(240, 184,
               g.has(Letter) ? L"谢谢你听到最后。原存档可以继续探索。"
                             : L"继续游戏，在电话中选择「夜间投递」进入番外。",
               Dim, 12, C);
        rule(c, 104, 207, 272);
        c.text(240, 221, g.pad ? L"A  返回标题" : L"回车  返回标题", Gold, 12, C);
        break;
    }
    default:
        break;
    }
    if (g.saveFailed) {
        c.rect(113, 1, 254, 16, Black);
        c.text(240, 2, L"存档写入失败，请检查本地存储权限", Blood, 12, C);
    }
}
} // namespace tide
