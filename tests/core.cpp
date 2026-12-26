#include "game.hpp"
#include "synth.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cwchar>
#include <initializer_list>

using namespace tide;
namespace {
int checks = 0;
#define CHECK(e)                                                                                                  \
    do {                                                                                                          \
        ++checks;                                                                                                 \
        if (!(e)) {                                                                                               \
            std::fprintf(stderr, "failed at %s(%d): %s\n", __FILE__, __LINE__, #e);                               \
            std::exit(1);                                                                                         \
        }                                                                                                         \
    } while (0)
void tick(Game& g, int n, uint32_t keys = 0, uint32_t tapped = 0) {
    for (int i = 0; i < n; i++) {
        g.sounds.n = 0;
        g.tick({keys, i == 0 ? tapped : 0});
    }
}
void tap(Game& g, uint32_t key) {
    tick(g, 1, key, key);
}
void dismiss(Game& g) {
    if (g.mode == Mode::Talk) {
        tick(g, 18);
        tap(g, Back);
    }
    CHECK(g.mode == Mode::Playing);
}
void graph(uint32_t seed) {
    World w;
    w.build(seed);
    uint64_t visited = 1;
    int items = 0, phones = 0, bosses = 0;
    for (int i = 0; i < RoomCount; i++) {
        auto& r = w[i];
        CHECK(r.id == i && r.floors.n > 0 && *r.name.zh && *r.name.en);
        for (int j = 0; j < i; j++)
            CHECK(r.col != w[j].col || r.row != w[j].row);
        for (auto& pl : r.floors)
            CHECK(pl.x >= 0 && pl.x + pl.w <= W && pl.w > 0 && pl.y <= Ground && pl.y >= 44);
        for (int k : r.pattern)
            CHECK(k >= 0 && k < r.knots.n);
        for (auto& pair : r.pairs) {
            bool foundA = false, foundB = false;
            for (auto& f : r.floors) {
                if (f.y == pair.ay && pair.ax >= f.x && pair.ax <= f.x + f.w)
                    foundA = true;
                if (f.y == pair.by && pair.bx >= f.x && pair.bx <= f.x + f.w)
                    foundB = true;
            }
            CHECK(foundA && foundB);
        }
        if (r.boss)
            ++bosses;
        for (int k = 0; k < 4; k++) {
            auto& e = r.exits[k];
            if (e.target < 0)
                continue;
            auto& a = w[e.target];
            CHECK(a.exits[k ^ 1].target == i);
            CHECK(a.col == r.col + (k == 0 ? -1 : k == 1 ? 1 : 0));
            CHECK(a.row == r.row + (k == 2 ? -1 : k == 3 ? 1 : 0));
            bool stands = false;
            for (auto& f : r.floors)
                if (f.y == e.y && f.kind != Kind::Echo && e.x >= f.x && e.x <= f.x + f.w)
                    stands = true;
            CHECK(stands);
        }
        for (auto& it : r.items) {
            if (it.type == Object::Memory) {
                CHECK(Relics[it.id] == i);
                ++items;
            }
            if (it.type == Object::Phone)
                ++phones;
        }
    }
    uint32_t abilities = 0;
    for (int pass = 0; pass < RoomCount; pass++) {
        for (int i = 0; i < RoomCount; i++)
            if (visited & bit(i)) {
                for (auto& it : w[i].items) {
                    if (it.type == Object::Boot)
                        abilities |= Boot;
                    if (it.type == Object::Lung)
                        abilities |= Lung;
                    if (it.type == Object::Lever || it.type == Object::Bell)
                        abilities |= it.id;
                }
                for (auto& e : w[i].exits)
                    if (e.target >= 0 && !(e.need & ~(abilities | Solved | Defeated)))
                        visited |= bit(e.target);
            }
    }
    CHECK(bits(visited) == MainRooms && items == MemoryCount && phones == TelCount && bosses == 5);
    CHECK(abilities == (Tools | Fuses | Bells));
}
void physical() {
    Game g;
    g.start(0, 0);
    dismiss(g);
    tap(g, Jump);
    tick(g, 46, Jump);
    CHECK(g.p.y < Ground - 55 && g.p.y > Ground - 61);
    tick(g, 59);
    CHECK(g.p.on >= 0);
    tap(g, Jump);
    tick(g, 20);
    CHECK(g.p.y > Ground - 22);
    tick(g, 60);
    CHECK(g.p.on >= 0);
    g.give(Tools);
    tap(g, Jump);
    tick(g, 43, Jump);
    tap(g, Jump);
    tick(g, 44, Jump);
    CHECK(g.p.y < Ground - 100 && g.p.airUsed);
    auto x = g.p.x;
    tap(g, Right | Dash);
    tick(g, 19, Right);
    CHECK(g.p.x - x >= 58 && g.p.boostUsed);
    g.enter(2, 240, 140);
    g.run().hp = 3;
    tap(g, Down | Jump);
    tick(g, 70);
    CHECK(g.p.y == Ground);
    g.enter(1, 80, Ground);
    tap(g, Ring);
    CHECK(g.ring.reveal > 4);
    tick(g, 603);
    CHECK(g.ring.reveal == 0);
    g.p.y = 251;
    g.p.on = -1;
    g.p.invul = 0;
    int hp = g.run().hp;
    tick(g, 1);
    CHECK(g.run().hp == hp - 1 && g.p.y == Ground);
    tick(g, 95);
    g.run().hp = 1;
    g.p.invul = 0;
    g.hurt(1);
    CHECK(g.mode == Mode::Dying);
    tick(g, 168);
    CHECK(g.mode == Mode::Playing && g.run().hp == g.hpMax() && g.run().deaths == 1);
    tick(g, 220, Retry);
    CHECK(g.retryLatched && g.roomTime > .87f);
    tick(g, 1);
    CHECK(!g.retryLatched);
    g.enter(5, 410, Ground);
    tap(g, Ring);
    CHECK(g.hunter.time > 2);
    tick(g, 148);
    CHECK(std::abs(g.hunter.x - 410) < 2);
    g.enter(7, 330, Ground);
    tick(g, 70);
    g.p.on = -1;
    g.p.coyote = .07f;
    g.p.y = 221;
    tap(g, Jump);
    CHECK(g.p.vy < -280 && !g.p.airUsed);
}
void collect(Game& g, Object type) {
    for (auto& it : g.room().items)
        if (it.type == type) {
            g.p.x = float(it.x);
            g.p.y = float(it.y);
            auto target = g.nearTarget();
            CHECK(target.item == &it);
            g.interact(target);
            dismiss(g);
            return;
        }
    CHECK(false);
}
// Checks story/gate state in both acquisition orders. Movement is exercised
// separately, so these tests can isolate a broken dependency or checkpoint.
void route(Game& g, std::initializer_list<int> path) {
    for (int id : path) {
        auto& r = g.room();
        if (g.currentKnot()) {
            int steps = r.pattern.n;
            for (int j = 0; j < steps; j++) {
                auto k = g.currentKnot();
                CHECK(k);
                g.p.x = float(k->x);
                g.p.y = float(k->y + 12);
                g.chime();
                CHECK(g.sequence == j + 1);
            }
            CHECK(g.cleared());
            if (r.boss) {
                tick(g, 150);
                dismiss(g);
            }
        }
        int idx = r.via(id);
        CHECK(idx >= 0);
        if (!g.open(r.exits[idx]))
            std::fprintf(stderr, "Door %d -> %d, need %u, flags %u, solved %d\n", r.id, id, r.exits[idx].need,
                         g.run().flags, int(g.cleared()));
        CHECK(g.open(r.exits[idx]));
        g.useDoor(idx);
        CHECK(g.room().id == id);
        dismiss(g);
        CHECK(validProfile(g.data));
    }
}
void west(Game& g) {
    route(g, {3, 4, 5, 6});
    CHECK(!g.open(g.room().exits[0]));
    collect(g, Object::Boot);
    route(g, {7, 8, 9, 10});
    collect(g, Object::Bell);
    route(g, {11, 12, 3, 2});
}
void east(Game& g) {
    route(g, {13, 14, 15, 16});
    CHECK(!g.open(g.room().exits[1]));
    collect(g, Object::Lung);
    route(g, {17, 18, 19, 20});
    collect(g, Object::Bell);
    route(g, {21, 22, 13, 2});
}
void complete(uint32_t seed, bool right) {
    Game g;
    g.init({}, 261226, 9773);
    g.start(seed ? 1 : 0, seed);
    dismiss(g);
    route(g, {1});
    CHECK(!g.open(g.room().exits[1]));
    route(g, {2});
    if (right) {
        east(g);
        west(g);
    } else {
        west(g);
        east(g);
    }
    CHECK(!g.open(g.room().exits[2]));
    route(g, {1, 24, 28, 29, 30, 31, 32, 33});
    collect(g, Object::Bell);
    CHECK(g.has(Bells));
    CHECK(g.phoneCount() == 7);
    g.interact({&g.room().items[0], -1});
    CHECK(g.mode == Mode::Phone);
    g.cursor = 0;
    tap(g, Use);
    CHECK(g.room().id == 2);
    route(g, {34, 36, 35});
    route(g, {36, 35});
    collect(g, Object::Lever);
    route(g, {36, 37, 36, 37});
    collect(g, Object::Lever);
    route(g, {36, 38, 39});
    CHECK(g.has(Fuses) && g.phoneCount() == TelCount - 1);
    g.p.x = 60;
    g.interact(g.nearTarget());
    CHECK(g.mode == Mode::Confirm);
    tap(g, Left);
    tap(g, Use);
    CHECK(g.mode == Mode::Ending && g.ending == 1);
    CHECK(g.data.endings == 2 && g.data.wins == 1 && g.data.records[g.slot][1]);
    CHECK(g.phoneCount() == TelCount && g.has(Post));
    g.resume(g.slot);
    CHECK(g.room().id == 39);
    g.p.x = 420;
    g.interact(g.nearTarget());
    tap(g, Right);
    tap(g, Use);
    CHECK(g.mode == Mode::Ending && g.ending == 0);
    for (int n : Relics) {
        g.enter(n, 50, Ground);
        collect(g, Object::Memory);
    }
    CHECK(g.hpMax() == 7);
    g.enter(39, 240, 135);
    tap(g, Ring);
    tick(g, 114);
    tap(g, Ring);
    CHECK(g.mode == Mode::Confirm && g.question == Question::Recall);
    tap(g, Right);
    tap(g, Use);
    CHECK(g.mode == Mode::Ending && g.data.endings == 7 && g.data.wins == 3);
    CHECK(validProfile(g.data));
    Profile backup = g.data;
    backup.runs[g.slot].room = 400;
    CHECK(!validProfile(backup));
}
void controls() {
    Game g;
    g.init({}, 261226, 5);
    CHECK(g.cursor == 1);
    CHECK(g.pointer(115, 206, true) == Use && g.cursor == 5);
    tap(g, Use);
    CHECK(g.mode == Mode::About && g.pointer(163, 164, true) == Use && g.cursor == 1);
    CHECK(g.pointer(74, 166, true) == 0 && g.copyRequest == -1);
    CHECK(g.pointer(187, 137, true) == Use && g.cursor == 0);
    tap(g, Back);
    CHECK(!g.availableSlots());
    g.cursor = 1;
    for (int i = 0; i < 4; i++)
        tap(g, Down);
    tap(g, Use);
    CHECK(g.mode == Mode::About && g.copyRequest == -1 && !g.isPlayView());
    CHECK(std::wcscmp(Creator, L"风风风风风子") == 0);
    tap(g, Use);
    CHECK(g.copyRequest == 0 && std::wcscmp(g.requestedContact(), L"support@zhtianqi.cn") == 0);
    tap(g, Down);
    tap(g, Use);
    CHECK(g.copyRequest == 1 && std::wcscmp(g.requestedContact(), L"https://zhtianqi.cn") == 0);
    const wchar_t* repo = L"https://github.com/tqluffy/SunkenBell";
    tap(g, Down);
    tap(g, Use);
    CHECK(g.copyRequest == 2 && g.requestedContact() && std::wcscmp(g.requestedContact(), repo) == 0);
    tap(g, Down);
    CHECK(g.cursor == 0);
    tap(g, Up);
    CHECK(g.cursor == 2);
    for (Language language : {Language::Chinese, Language::English}) {
        g.language = language;
        g.copyRequest = -1;
        CHECK(g.pointer(130, 179, false) == 0 && g.cursor == 2 && !g.requestedContact());
        CHECK(g.pointer(80, 166, true) == 0);
        CHECK(g.pointer(80, 192, true) == 0);
        for (int x : {68, 170, 402}) {
            tap(g, g.pointer(x, 179, true));
            CHECK(g.cursor == 2 && g.requestedContact() && std::wcscmp(g.requestedContact(), repo) == 0);
        }
        g.copyStatus = 1;
        tap(g, Right);
        CHECK(g.cursor == 0 && !g.copyStatus);
        tap(g, Left);
        tap(g, Jump); // Gamepad A / Space
        CHECK(g.cursor == 2 && g.requestedContact() && std::wcscmp(g.requestedContact(), repo) == 0);
    }
    g.copyRequest = contact::Count;
    CHECK(!g.requestedContact());
    tap(g, Back);
    CHECK(g.mode == Mode::Title && g.cursor == 5 && g.copyRequest == -1);
    tap(g, Down);
    tap(g, Down);
    CHECK(g.cursor == 1);
    tap(g, Use);
    dismiss(g);
    tick(g, 85);
    auto old = g.run().ticks;
    tap(g, Back);
    tick(g, 19);
    CHECK(g.run().ticks == old);
    tap(g, Down);
    tap(g, Use);
    CHECK(g.mode == Mode::Map);
    tap(g, BookKey);
    CHECK(g.mode == Mode::Journal);
    tap(g, Right);
    tap(g, Use);
    CHECK(g.mode == Mode::Manual);
    tap(g, Back);
    tap(g, BookKey);
    CHECK(g.mode == Mode::Pause);
    tap(g, Back);
    g.returnToTitle();
    tap(g, Down);
    tap(g, Use);
    CHECK(g.mode == Mode::Confirm);
    tap(g, Use);
    CHECK(g.mode == Mode::Title && g.run().ticks == old);
    tap(g, Down);
    tap(g, Use);
    CHECK(g.mode == Mode::Seed);
    tap(g, Up);
    CHECK(g.custom != g.daily);
    tap(g, Ring);
    tap(g, Use);
    CHECK(g.slot == 1 && g.run().seed == g.daily && g.availableSlots() == 2);
    CHECK(g.data.runs[0].ticks == old);
}
void languages() {
    Game g;
    g.init({}, 261226, 1);
    CHECK(!g.english());
    // The first row must be accessible from either menu, even mid-run.
    tap(g, g.pointer(115, 189, true));
    CHECK(g.mode == Mode::Options && g.cursor == option::LanguageRow);
    tap(g, Right);
    CHECK(g.english() && !g.availableSlots() && !g.dirty);
    tap(g, Left);
    CHECK(!g.english());
    tap(g, Use);
    CHECK(g.english());
    tap(g, Up);
    CHECK(g.cursor == option::Return);
    tap(g, Use);
    CHECK(g.mode == Mode::Title && g.cursor == 4);
    tap(g, g.pointer(115, 137, true));
    CHECK(g.mode == Mode::Talk && g.english());
    CHECK(!std::wcscmp(g.tr(g.script.pages[0].who), L"Qiao He   /   Dive Log"));
    dismiss(g);
    g.enter(1, 46, Ground);
    g.message({L"等我", L"Wait for me"});
    const auto pos = g.p.x;
    const auto oldTime = g.run().ticks;
    const auto volumes = g.options().volume;
    tap(g, Back);
    CHECK(g.mode == Mode::Pause);
    tap(g, g.pointer(205, 172, true));
    CHECK(g.mode == Mode::Options && g.cursor == option::LanguageRow);
    tap(g, g.pointer(340, 60, true));
    CHECK(!g.english());
    CHECK(!std::wcscmp(g.tr(g.room().name), L"检票口"));
    CHECK(!std::wcscmp(g.tr(g.toast), L"等我"));
    tap(g, Right);
    CHECK(g.english());
    CHECK(!std::wcscmp(g.tr(g.room().name), L"Ticket Gate"));
    CHECK(!std::wcscmp(g.tr(g.toast), L"Wait for me"));
    CHECK(g.options().volume == volumes && !g.run().assisted);
    CHECK(g.pointer(257, 76, true) == 0 && g.cursor == option::Volume && g.options().volume == 1);
    CHECK(g.pointer(321, 91, true) == 0 && g.cursor == option::Brightness && g.options().brightness == 1);
    tap(g, g.pointer(300, 205, true));
    CHECK(g.mode == Mode::Pause);
    tap(g, Back);
    CHECK(g.mode == Mode::Playing && g.p.x == pos && g.run().ticks == oldTime);
    for (int i = 0; i < RoomCount; i++) {
        CHECK(g.world[i].name.en[0] && g.world[i].name.zh[0]);
        CHECK(objective(0, i).en[0] && objective(0, i).zh[0]);
    }
    for (auto gate : {Boot, Lung, Tools, West, East, Abyss, Bells, Stamps, Fuses, Solved, Defeated, Post})
        CHECK(*requirement(gate, 0).zh && *requirement(gate, 0).en);
}

void customControls() {
    Game g;
    g.init({}, 261226, 2);
    CHECK(g.bindings.valid());
    tap(g, g.pointer(120, 188, true));
    CHECK(g.mode == Mode::Options);
    tap(g, g.pointer(117, option::Top + option::Controls * option::Height + 5, true));
    CHECK(g.mode == Mode::Bindings && g.cursor == 0 && !g.isPlayView());
    auto select = [&](int row, int col) {
        tap(g, g.pointer(bind::X + col * bind::Width + 30, bind::Y + bind::Height * row + 6, true));
        CHECK(g.cursor == row && g.editor.column == col && g.editor.waiting);
    };
    select(4, 0);
    g.captureButton('V', false);
    CHECK(g.bindings.lookup('V') == Jump && !g.bindings.lookup(32) && g.controlsDirty);
    CHECK(std::wcscmp(g.button(Jump), L"V") == 0);
    select(4, 1);
    g.captureButton(5, false);
    CHECK(g.bindings.lookup(5) == Jump && !g.bindings.lookup('Z'));
    select(4, 0);
    g.captureButton('J', false);
    CHECK(g.editor.waiting && g.editor.conflict == 5 && g.bindings.lookup('J') == Ring);
    g.captureButton(27, false);
    CHECK(!g.editor.waiting && g.bindings.lookup('V') == Jump);
    select(4, 0);
    g.captureButton('J', false);
    g.captureButton('J', false);
    CHECK(g.bindings.lookup('V') == Ring && g.bindings.lookup('J') == Jump && g.bindings.valid());
    select(4, 1);
    g.captureButton(46, false);
    CHECK(!g.bindings.lookup(5));
    select(4, 1);
    g.captureButton('M', false);
    CHECK(g.editor.notice == bind::Notice::NeedKey);
    g.captureButton(27, false);
    select(5, 2);
    g.captureButton(14, true);
    g.captureButton(14, true);
    CHECK(g.bindings.lookup(14, true) == Ring && g.bindings.lookup(15, true) == Use);
    select(7, 0);
    g.captureButton(16, true);
    CHECK(g.editor.waiting);
    g.captureButton(27, false);
    tap(g, g.pointer(80, bind::Footer + 4, true));
    CHECK(g.editor.reset);
    tap(g, Back);
    CHECK(!g.editor.reset && !g.bindings.lookup(32));
    tap(g, Use);
    tap(g, Use);
    CHECK(g.bindings.lookup(32) == Jump && g.bindings.lookup(15, true) == Ring);
    tap(g, Back);
    CHECK(g.mode == Mode::Options && g.cursor == option::Controls);
    tap(g, Back);
    CHECK(g.mode == Mode::Title);
    g.start(0, 0);
    dismiss(g);
    tap(g, Back);
    tap(g, g.pointer(210, 172, true));
    tap(g, g.pointer(120, option::Top + option::Controls * option::Height + 4, true));
    CHECK(g.mode == Mode::Bindings && g.isPlayView());
    select(5, 0);
    g.captureButton('Q', false);
    tap(g, Back);
    tap(g, Back);
    tap(g, Back);
    CHECK(g.mode == Mode::Playing);
    tap(g, g.bindings.lookup('Q'));
    CHECK(g.run().rings == 1);
}
void audio() {
    Synth s;
    int16_t data[2048]{};
    int peak = 0, above = 0;
    for (int n = 0; n < 200; n++) {
        if (n % 6 == 1)
            s.trigger({Sfx((n / 6) % 26), .25f, 2});
        s.render(data, 1024, n % 6, .35f, 8, false);
        for (int value : data) {
            peak = std::max(peak, std::abs(value));
            above += std::abs(value) > 180;
        }
    }
    CHECK(peak > 2000 && peak < 32200 && above > 20000);
    for (int n = 0; n < 20; n++)
        s.render(data, 1024, 0, 0, 0, true);
    for (int value : data)
        CHECK(value == 0);
}
} // namespace
int main(int argc, char** argv) {
    if (argc > 1) {
        std::printf(
            "tide_tests - verify game logic and audio\nUsage: tide_tests [-h|--help]\nExample: tide_tests\nNo "
            "arguments: run tests. Exit 0 if successful, 1 on test failure, 2 on unknown option.\n");
        return argc == 2 && (!std::strcmp(argv[1], "--help") || !std::strcmp(argv[1], "-h")) ? 0 : 2;
    }
    for (unsigned i = 0; i <= 120; i++)
        graph(i * 7901);
    physical();
    controls();
    languages();
    customControls();
    audio();
    for (unsigned seed : {0u, 1u, 261226u, 999999u, 347392u}) {
        complete(seed, false);
        complete(seed, true);
    }
    std::printf("%d checks passed: 121 worlds, 10 progression routes, physics, menus, languages, endings and "
                "stereo synthesis.\n",
                checks);
    return 0;
}
