#include "game.hpp"
#include <cstdlib>

namespace tide {
namespace {
float toward(float a, float b, float maxStep) {
    return a < b ? std::min(a + maxStep, b) : std::max(a - maxStep, b);
}
void fade(float& timer) {
    if (timer > 0)
        timer = std::max(0.f, timer - Step);
}
int wrap(int value, int count) {
    return (value + count) % count;
}
int horizontal(Input in) {
    return int(in.down(Right)) - int(in.down(Left));
}
constexpr uint64_t RoomMask = bit(RoomCount) - 1;
} // namespace
bool validProfile(const Profile& data) {
    const auto& o = data.opts;
    if (o.volume < 0 || o.volume > 10 || o.brightness < 0 || o.brightness > 4 || unsigned(o.assist) > 1 ||
        unsigned(o.shake) > 1 || unsigned(o.clock) > 1 || unsigned(o.fps120) > 1 || unsigned(o.fullscreen) > 1 ||
        data.last > 1 || data.endings > 7 || data.post > 1 || data.relics >= bit(MemoryCount))
        return false;
    for (auto n : data.bestSeeds)
        if (n > 999999)
            return false;
    uint64_t phoneMask = 0;
    for (int i : Phones)
        phoneMask |= bit(i);
    for (int i = 0; i < 2; i++) {
        const auto& r = data.runs[i];
        if (r.active > 1 || r.seed > 999999 || (r.active && ((r.seed != 0) != (i != 0))) || r.flags >= 2048 ||
            r.relics >= bit(MemoryCount) || r.assisted > 1 || r.room < 0 || r.room >= RoomCount || r.spawnX < 4 ||
            r.spawnX > W - 4 || r.spawnY < 44 || r.spawnY > Ground || r.hp < 0 || r.hp > 10 ||
            (r.visited & ~RoomMask) || (r.phones & ~phoneMask) || (r.solved & ~RoomMask))
            return false;
    }
    return true;
}

TrapState sample(const Trap& t, float time) {
    float x = float(t.x), y = float(t.y), w = float(t.reach), z = time + t.phase;
    switch (t.type) {
    case Danger::Thorn:
        return {x, y - 7, w, 7, 0, true, false};
    case Danger::Steam: {
        float phase = std::fmod(z, 3.25f);
        float h = 54 * clampf((phase - 2.05f) * 8, 0, 1) * clampf((3.10f - phase) * 6, 0, 1);
        return {x - w * .5f, y - h, w, h, phase, h > 0, phase >= 1.23f && phase < 2.06f};
    }
    case Danger::Ray: {
        float phase = std::fmod(z, 3.9f);
        return {x, y - 2, w, 5, phase, phase >= 2.6f && phase < 3.5f, phase >= 1.65f && phase < 2.6f};
    }
    case Danger::Wisp: {
        return {x + w * std::sin(z * 1.62f) - 6, y + 9 * std::sin(z * 2.85f) - 5, 12, 10, z, true, false};
    }
    case Danger::Jaw: {
        float phase = std::fmod(z, 3.6f);
        float dy = clampf((phase - 2.2f) * 6, 0, 1) * clampf((3.38f - phase) * 2, 0, 1);
        float end = 46 + dy * (y - 46);
        return {x - w * .5f, end - 20, w, 20, phase, dy > .1f, phase >= 1.32f && phase < 2.2f};
    }
    default:
        return {x, y, 0, 0, z, false, false};
    }
}

bool Game::open(const Door& d) const {
    if (d.target < 0)
        return false;
    uint32_t have = run().flags | (cleared() ? uint32_t(Solved | Defeated) : 0);
    return (d.need & ~have) == 0;
}
bool Game::taken(const Item& item) const {
    switch (item.type) {
    case Object::Boot:
        return has(Boot);
    case Object::Lung:
        return has(Lung);
    case Object::Bell:
    case Object::Lever:
    case Object::Stamp:
        return has(item.id);
    case Object::Letter:
        return has(Letter);
    case Object::Memory:
        return (run().relics & bit(item.id)) != 0;
    default:
        return false;
    }
}
int Game::phone(int index) const {
    for (int n : Phones)
        if ((run().phones & bit(n)) && !index--)
            return n;
    return 2;
}

bool Game::isPlayView() const {
    if (mode == Mode::Title || mode == Mode::Seed || mode == Mode::Continue || mode == Mode::Archive ||
        mode == Mode::About || mode == Mode::Credits)
        return false;
    if (mode == Mode::Options || mode == Mode::Manual || mode == Mode::Bindings)
        return previous == Mode::Pause;
    if (mode == Mode::Confirm)
        return question != Question::Exit && question != Question::Replace;
    if (mode == Mode::Ending)
        return false;
    return true;
}
Target Game::nearTarget() const {
    Target result{};
    float best = 27 * 27;
    auto near = [&](float x, float y) {
        float distance = d2(p.x, p.y, x, y);
        if (distance > best)
            return false;
        best = distance;
        return true;
    };
    for (auto& item : room().items) {
        if (taken(item) && item.type != Object::Bell && item.type != Object::Letter)
            continue;
        if (near(float(item.x), float(item.y)))
            result = {&item, -1};
    }
    for (int i = 2; i <= 3; i++) {
        const auto& d = room().exits[i];
        if (d.target >= 0 && near(float(d.x), float(d.y)))
            result = {nullptr, i};
    }
    return result;
}
const Knot* Game::currentKnot() const {
    return !cleared() && sequence < room().pattern.n ? &room().knots[room().pattern[sequence]] : nullptr;
}
const Pair* Game::currentPair() const {
    return !cleared() && sequence < room().pairs.n ? &room().pairs[sequence] : nullptr;
}
Text Game::task() const {
    if (currentPair())
        return charged() ? Text{L"别再敲铃，赶到青色踏板上", L"Reach the blue plate without ringing again."}
                         : Text{L"站上金色踏板敲铃，再去踩青色踏板", L"Ring on gold, then stand on blue."};
    if (has(Post) && !has(Letter) && room().id < MainRooms)
        return Text{L"在任意沿线电话选择「夜间投递」", L"Choose Night Mail at any phone."};
    if (fighting())
        return Text{L"避开红光，靠近亮起的铃桩敲铃", L"Avoid red marks. Ring at the lit posts."};
    if (currentKnot())
        return Text{L"按亮起的次序，靠近铃桩敲铃", L"Ring beside each post as it lights up."};
    if (room().id == 10 && !has(West))
        return Text{L"唤醒病房中央的大钟", L"Wake the bell in the middle of Vine Ward."};
    if (room().id == 20 && !has(East))
        return Text{L"唤醒广播室中央的大钟", L"Wake the bell in the Radio Room."};
    if (room().id == 33 && !has(Abyss))
        return Text{L"唤醒失物招领处的大钟", L"Wake the bell in Lost and Found."};
    return objective(run().flags, room().id);
}
void Game::sound(Sfx type, float x, int pitch) {
    sounds.add({type, clampf((x - 240) / 265.f, -.9f, .9f), pitch});
}
void Game::burst(float x, float y, Fx type, int count, float speed) {
    for (int i = 0; i < count; i++) {
        Particle& t = particles[(particleIndex++) % particles.size()];
        float angle = effects.unit() * Tau, v = (.18f + .82f * effects.unit()) * speed;
        t = {x,
             y,
             std::cos(angle) * v,
             std::sin(angle) * v - 18.f,
             0,
             .22f + effects.unit() * .5f,
             type,
             effects.range(0, 5)};
        if (type == Fx::Dust || type == Fx::Drops)
            t.vy = -std::abs(t.vy);
        if (type == Fx::Bubble || type == Fx::Note)
            t.ttl += .32f;
    }
}
void Game::setMode(Mode m, int at) {
    mode = m;
    modeTime = 0;
    cursor = at;
    retryTime = 0;
}
void Game::init(const Profile& profile, uint32_t dailyKey, uint32_t randomSeed) {
    data = validProfile(profile) ? profile : Profile{};
    slot = int(data.last);
    daily = custom = std::max(1u, dailyKey % 1000000u);
    entropy = randomSeed;
    world.build(0);
    setMode(Mode::Title, availableSlots() ? 0 : 1);
}
void Game::start(int which, uint32_t seed) {
    slot = which;
    data.last = slot;
    run() = Run{};
    run().active = 1;
    run().seed = which ? std::max(1u, seed % 1000000u) : 0;
    run().assisted = options().assist;
    run().hp = hpMax();
    world.build(run().seed);
    enter(0, 64, Ground);
    talk(newGameStory());
}
void Game::resume(int which) {
    if (!data.runs[which].active)
        return;
    slot = which;
    data.last = slot;
    world.build(run().seed);
    if (run().hp <= 0)
        run().hp = hpMax();
    if (options().assist)
        run().assisted = 1;
    run().hp = std::min(run().hp, hpMax());
    enter(run().room, run().spawnX, run().spawnY);
}
void Game::returnToTitle() {
    mark();
    setMode(Mode::Title, availableSlots() ? 0 : 1);
    ending = -1;
}
void Game::enter(int id, int x, int y, bool announce) {
    setMode(Mode::Playing);
    bool first = !(run().visited & bit(id));
    run().room = id;
    run().visited |= bit(id);
    run().spawnX = x;
    run().spawnY = y;
    playTime = float(run().ticks % 720000) / 120.f;
    roomTime = 0;
    freeze = 0;
    shake = 0;
    flash = 0;
    travel = .32f;
    banner = announce ? 2.55f : 0;
    toastTime = hintTime = win = signal = beat = homeTap = apparition = 0;
    sequence = attackNo = homeCount = 0;
    doorWait = .28f;
    hunter = Hunter{};
    attack = Attack{};
    attack.delay = 1.35f;
    p = Player{};
    p.x = p.safeX = float(x);
    p.y = p.safeY = float(y);
    p.facing = x > W / 2 ? -1 : 1;
    p.invul = .64f;
    ring = Pulse{};
    for (int i = 0; i < room().floors.n; i++) {
        const auto& f = room().floors[i];
        if (y == f.y && x >= f.x && x < f.x + f.w)
            p.on = i;
    }
    for (auto& pt : particles)
        pt.ttl = 0;
    if (cleared())
        sequence = room().steps();
    for (auto& item : room().items)
        if (item.type == Object::Phone) {
            run().phones |= bit(id);
            run().hp = hpMax();
        }
    if (fighting())
        run().hp = hpMax();
    wakeRoom(first);
    mark();
}
void Game::wakeRoom(bool first) {
    if (fighting()) {
        if (first)
            talk(arenaStory(room().boss, false));
        return;
    }
    if (room().id == 2) {
        int n = bits(run().flags & Bells);
        if (n && !(run().seen & bit(12 + n))) {
            run().seen |= bit(12 + n);
            Script s;
            if (n == 1)
                s.add(
                    Text{L"没有拿起的听筒", L"Receiver on the Hook"},
                    Text{L"「姐姐，你现在是一个人吗？」", L"\"Sis, are you down there all by yourself?\""},
                    Text{L"「那为什么我听得见两个人在喘气？」", L"\"Then why can I hear two people breathing?\""});
            if (n == 2)
                s.add(Text{L"没有拿起的听筒", L"Receiver on the Hook"},
                      Text{L"我按住胸口。电话里的心跳却没有慢下来。",
                           L"I held my breath. The heartbeat on the line raced on."},
                      Text{L"它问我，能不能把头盔借给它戴一下。", L"It asked if it could try on my helmet."});
            if (n == 3)
                s.add(Text{L"没有拿起的听筒", L"Receiver on the Hook"},
                      Text{L"「别让水里那个孩子跟着你上来，姐姐。」",
                           L"\"Sis, don't let the child in the water follow you up.\""},
                      Text{L"听筒里传来急促的敲击。有人把电话线咬断了。",
                           L"A frantic tapping. Something bit through the line."});
            talk(s);
            sound(Sfx::Phone, 157);
            apparition = 2.4f;
            return;
        }
    }
    if (room().id == 39 && first) {
        talk(recalledStory(4));
        return;
    }
    if (room().id == 41 && first) {
        talk(postStory(0));
        return;
    }
    if (currentPair()) {
        teach(Text{L"站上金色踏板敲铃，再赶到青色踏板。途中别再敲",
                   L"Ring on the gold plate. Get to blue without ringing again."},
              5);
        return;
    }
    if (room().id == 39 && has(Post) && !has(Letter)) {
        teach(Text{L"新线路已开通。返回司铃台的电话，选择「夜间投递」",
                   L"New line. Use the phone on the Bell Deck to reach Night Mail."},
              8);
        return;
    }
    if (!first && room().id > 2)
        return;
    switch (room().id) {
    case 0:
        teach(Text{L"移动越过浮桥，长按跳跃可以跳得更远", L"Cross the pier. Hold Jump to go farther."}, 8);
        break;
    case 1:
        teach(Text{L"敲铃能让水上的虚影变成路。靠近物件可以调查",
                   L"Ring to reveal paths. Move closer to inspect objects."},
              7);
        break;
    case 2:
        teach(Text{L"左右两条路都能走。打开地图查看下一步",
                   L"Both paths are open. Check your map for the next step."},
              6);
        break;
    case 4:
        teach(Text{L"收集遗物，每四件增加一点体力", L"Every four relics add one heart."}, 4.4f);
        break;
    case 5:
    case 15:
        teach(Text{L"靠近发光的铃桩敲铃。看到红线就离开原地",
                   L"Ring near the lit post. When a red line appears, move!"},
              7);
        break;
    case 6:
    case 16:
        teach(Text{L"中央架子上有一件潜水装备。沿线电话可以传送",
                   L"Gear on the middle shelf. Use a phone to travel."},
              6);
        break;
    case 7:
        teach(Text{L"在空中冲刺，越过长长的断梁", L"Dash in midair to clear the broken span."}, 5);
        break;
    case 13:
        teach(Text{L"当心蒸汽。管口发红时准备起跳", L"Watch for steam. Get ready to jump when a vent glows red."},
              4.5f);
        break;
    case 17:
        teach(Text{L"腾空后再跳一次，登上烟囱", L"Jump again in midair to climb the flue."}, 5);
        break;
    case 24:
        teach(Text{L"先用二段跳升高，再用冲刺赶路", L"Double jump for height, then dash for distance."}, 5);
        break;
    case 36:
        teach(Text{L"分别前往东西两侧，放下配重", L"Drop the weights east and west of the Bell Deck."}, 5);
        break;
    default:
        break;
    }
}
void Game::talk(const Script& text) {
    script = text;
    pageAt = 0;
    if (text.count)
        setMode(Mode::Talk);
}
void Game::confirm(Question q) {
    returnPage = mode;
    oldCursor = cursor;
    question = q;
    setMode(Mode::Confirm, 1);
}
void Game::finish(int id, bool replay) {
    ending = id;
    fromArchive = replay;
    script = finishStory(id);
    pageAt = 0;
    freshRecord = false;
    if (!replay && id == 3) {
        data.post = 1;
        give(Letter);
    } else if (!replay) {
        give(Post);
        run().phones |= bit(41);
        data.endings |= (1u << id);
        data.wins++;
        mark();
        uint64_t& record = data.records[slot][id];
        if (!run().assisted && (!record || run().ticks < record)) {
            record = run().ticks;
            freshRecord = true;
            if (slot == 1)
                data.bestSeeds[id] = run().seed;
        }
    }
    setMode(Mode::Ending);
    sound(Sfx::Finish, 240, id);
}
void Game::progress(int delta, int count) {
    if (count > 0 && delta) {
        cursor = wrap(cursor + delta, count);
        sound(Sfx::Move);
    }
}
void Game::tick(Input in) {
    uiTime += Step;
    modeTime += Step;
    fade(saveLight);
    if (in.tap(Full)) {
        data.opts.fullscreen ^= 1;
        mark();
    }
    if (mode == Mode::Playing)
        play(in);
    else
        menu(in);
    if (uiTime > 7200)
        uiTime -= 7200;
}
// Mouse coordinates are converted to 480 x 270 before hit testing. Return
// button edges to the same menu state machine used by the keyboard and pad.
uint32_t Game::pointer(int x, int y, bool click) {
    if (unsigned(x) >= W || unsigned(y) >= H)
        return 0;
    auto inside = [&](int u, int v, int w, int h) { return x >= u && x < u + w && y >= v && y < v + h; };
    auto hover = [&](int i) {
        if (i != cursor) {
            sound(Sfx::Move);
            cursor = i;
            copyStatus = 0;
        }
        pad = false;
    };
    unsigned select = click ? uint32_t(Use) : 0u;
    switch (mode) {
    case Mode::Title:
        if (inside(43, 115, 145, 119)) {
            int i = (y - 115) / 17;
            if (i == 0 && !availableSlots())
                return 0;
            hover(i);
            return select;
        }
        break;
    case Mode::About:
        for (int i = 0; i < contact::Count; ++i) {
            if (inside(contact::Left, contact::rowY(i), contact::Width, contact::Height)) {
                hover(i);
                return select;
            }
        }
        if (click && inside(277, 229, 108, 25))
            return Back;
        break;
    case Mode::Continue:
        if (inside(89, 85, 303, 96)) {
            hover((y - 85) / 48);
            return select;
        }
        break;
    case Mode::Pause:
        if (inside(152, 62, 186, 147)) {
            hover((y - 62) / 21);
            return select;
        }
        break;
    case Mode::Confirm:
        if (inside(153, 149, 193, 28)) {
            hover(x >= 248 ? 1 : 0);
            return select;
        }
        break;
    case Mode::Phone:
        if (inside(106, 55, 268, phoneCount() * 16)) {
            hover((y - 55) / 16);
            return select;
        }
        break;
    case Mode::Seed:
        if (inside(132, 91, 216, 62)) {
            hover((x - 132) / 36);
            return click ? (y < 117 ? Up : Down) : 0;
        }
        if (click && inside(129, 207, 223, 29))
            return x < 251 ? Use : Back;
        if (click && inside(238, 151, 142, 23))
            return x < 324 ? Dash : Ring;
        break;
    case Mode::Archive:
        if (inside(85, 92, 314, 92)) {
            hover((y - 92) / 23);
            return select;
        }
        if (click && inside(264, 32, 134, 29))
            return Right;
        break;
    case Mode::Bindings:
        if (editor.waiting)
            return 0;
        if (inside(39, bind::Y, bind::X + bind::Columns * bind::Width - 39, bind::Rows * bind::Height)) {
            int col = clampi((x - bind::X) / bind::Width, 0, 2);
            int row = (y - bind::Y) / bind::Height;
            if (cursor != row || editor.column != col)
                editor.clear();
            hover(row);
            editor.column = col;
            if (click && col == 1 && x >= bind::X + 2 * bind::Width - 17 && bindings.keys[row][1]) {
                clearAlternate();
                return 0;
            }
            return select;
        }
        if (inside(48, bind::Footer, 384, 17)) {
            int row = x < 240 ? bind::Reset : bind::Exit;
            if (cursor != row)
                editor.clear();
            hover(row);
            return select;
        }
        break;
    case Mode::Options:
        if (inside(82, option::Top, 313, option::Count * option::Height)) {
            hover((y - option::Top) / option::Height);
            if (!click)
                return 0;
            if (cursor == option::Return || cursor == option::Controls)
                return Use;
            if (cursor == option::Volume && x >= 249 && x < 360) {
                data.opts.volume = clampi((x - 249) / 11 + 1, 1, 10);
                mark();
                sound(Sfx::Move);
                return 0;
            }
            if (cursor == option::Brightness && x >= 304 && x < 360) {
                data.opts.brightness = clampi((x - 304) / 11, 0, 4);
                mark();
                sound(Sfx::Move);
                return 0;
            }
            return x >= 195 && x < 239 ? Left : Right;
        }
        break;
    case Mode::Journal:
        if (click && inside(34, 54, 141, 24) && (x >= 95) != bool(tab))
            return Right;
        if (click && inside(34, 82, 157, (tab ? 5 : 7) * 18)) {
            int first = clampi(cursor - 3, 0, tab ? 0 : MemoryCount - 7);
            hover(first + (y - 82) / 18);
            return select;
        }
        if (click && inside(234, 196, 176, 23) && tab)
            return Use;
        break;
    case Mode::Map:
        if (click)
            for (auto& r : world.rooms) {
                if ((run().visited & bit(r.id)) && inside(225 + r.col * 38, 117 + r.row * 18, 31, 17)) {
                    hover(r.id);
                    break;
                }
            }
        break;
    case Mode::Playing:
        if (click) {
            pad = false;
            if (auto k = currentKnot()) {
                if (d2(p.x, p.y - 10, float(k->x), float(k->y)) < sq(options().assist ? 64.f : 47.f))
                    return Ring;
            }
            return nearTarget() ? Use : Ring;
        }
        break;
    case Mode::Manual:
    case Mode::Talk:
    case Mode::Ending:
    case Mode::Dying:
    case Mode::Credits:
        return select;
    }
    if (click && (mode == Mode::Continue || mode == Mode::Archive) && inside(294, 201, 71, 40))
        return Back;
    return 0;
}
void Game::menu(Input in) {
    bool ok = in.tap(Use | Jump), cancel = in.tap(Back | Ring);
    int dy = in.stepY(), dx = in.stepX();
    switch (mode) {
    case Mode::Title:
        if (dy) {
            progress(dy, 7);
            if (cursor == 0 && !availableSlots())
                cursor = wrap(cursor + dy, 7);
        }
        if (cancel) {
            confirm(Question::Exit);
            break;
        }
        if (!ok)
            break;
        sound(Sfx::Ok);
        switch (cursor) {
        case 0:
            if (availableSlots() == 2)
                setMode(Mode::Continue, int(data.last));
            else if (availableSlots())
                resume(data.runs[0].active ? 0 : 1);
            break;
        case 1:
            selectedSlot = 0;
            if (data.runs[0].active)
                confirm(Question::Replace);
            else
                start(0, 0);
            break;
        case 2:
            custom = daily;
            setMode(Mode::Seed);
            break;
        case 3:
            tab = 0;
            setMode(Mode::Archive);
            break;
        case 4:
            previous = Mode::Title;
            setMode(Mode::Options);
            break;
        case 5:
            copyStatus = 0;
            copyRequest = -1;
            setMode(Mode::About);
            break;
        case 6:
            confirm(Question::Exit);
            break;
        }
        break;
    case Mode::About:
        if (dy || dx) {
            progress(dy ? dy : dx, contact::Count);
            copyStatus = 0;
        }
        if (cancel) {
            copyRequest = -1;
            setMode(Mode::Title, 5);
            sound(Sfx::Move);
        } else if (ok) {
            copyRequest = cursor;
            copyStatus = 0;
            modeTime = 0;
            sound(Sfx::Ok);
        }
        break;
    case Mode::Continue:
        progress(dy ? dy : dx, 2);
        if (cancel)
            setMode(Mode::Title);
        else if (ok) {
            sound(Sfx::Ok);
            resume(cursor);
        }
        break;
    case Mode::Seed: {
        progress(dx, 6);
        if (dy) {
            uint32_t unit = 1;
            for (int i = cursor; i < 5; i++)
                unit *= 10;
            int old = (custom / unit) % 10;
            custom = uint32_t(int(custom) + (wrap(old - dy, 10) - old) * int(unit));
            sound(Sfx::Move);
        }
        if (in.tap(Dash)) {
            entropy = mix(entropy + 771u);
            custom = 1 + (entropy % 999999u);
            sound(Sfx::Move);
        }
        if (in.tap(Ring)) {
            custom = daily;
            sound(Sfx::Move);
        }
        if (in.tap(Back))
            setMode(Mode::Title, 2);
        else if (ok) {
            selectedSlot = 1;
            if (!custom)
                custom = 1;
            if (data.runs[1].active)
                confirm(Question::Replace);
            else
                start(1, custom);
        }
        break;
    }
    case Mode::Confirm:
        progress(dy ? dy : dx, 2);
        if (cancel || (ok && cursor == 1)) {
            setMode(returnPage, oldCursor);
            sound(Sfx::Move);
            break;
        }
        if (ok) {
            sound(Sfx::Ok);
            switch (question) {
            case Question::Exit:
                quitting = true;
                break;
            case Question::Replace:
                start(selectedSlot, selectedSlot ? custom : 0);
                break;
            case Question::ToTitle:
                returnToTitle();
                break;
            case Question::Sever:
                finish(1);
                break;
            case Question::Signal:
                finish(0);
                break;
            case Question::Recall:
                finish(2);
                break;
            }
        }
        break;
    case Mode::Talk:
        if (modeTime < .12f)
            break;
        if (ok || cancel || in.tap(Right | Down)) {
            if (in.tap(Back) || ++pageAt >= script.count) {
                setMode(Mode::Playing);
                doorWait = .15f;
            } else {
                modeTime = 0;
                sound(Sfx::Page);
            }
        }
        break;
    case Mode::Pause:
        progress(dy, 7);
        if (cancel) {
            setMode(Mode::Playing);
            break;
        }
        if (!ok)
            break;
        sound(Sfx::Ok);
        switch (cursor) {
        case 0:
            setMode(Mode::Playing);
            break;
        case 1:
            previous = Mode::Pause;
            setMode(Mode::Map, room().id);
            break;
        case 2:
            previous = Mode::Pause;
            tab = 0;
            setMode(Mode::Journal);
            break;
        case 3:
            previous = Mode::Pause;
            setMode(Mode::Manual);
            break;
        case 4:
            restore();
            break;
        case 5:
            previous = Mode::Pause;
            setMode(Mode::Options);
            break;
        case 6:
            confirm(Question::ToTitle);
            break;
        }
        break;
    case Mode::Bindings:
        editBindings(in);
        break;
    case Mode::Options: {
        if (cursor == option::Controls && (ok || dx > 0) && !cancel) {
            editor = {};
            setMode(Mode::Bindings);
            sound(Sfx::Ok);
            break;
        }
        auto& o = data.opts;
        progress(dy, option::Count);
        if (cancel || (cursor == option::Return && ok)) {
            setMode(previous, previous == Mode::Pause ? 5 : 4);
            break;
        }
        if (cursor == option::Controls || cursor == option::Return)
            break;
        if (ok && !dx)
            dx = 1;
        if (dx) {
            switch (cursor) {
            case option::LanguageRow:
                language = english() ? Language::Chinese : Language::English;
                break;
            case option::Volume:
                o.volume = clampi(o.volume + dx, 0, 10);
                break;
            case option::Brightness:
                o.brightness = clampi(o.brightness + dx, 0, 4);
                break;
            case option::Assist:
                o.assist ^= 1;
                if (previous == Mode::Pause) {
                    if (o.assist) {
                        run().assisted = 1;
                        run().hp = hpMax();
                    } else
                        run().hp = std::min(run().hp, hpMax());
                }
                break;
            case option::Shake:
                o.shake ^= 1;
                break;
            case option::Clock:
                o.clock ^= 1;
                break;
            case option::FrameRate:
                o.fps120 ^= 1;
                break;
            case option::Fullscreen:
                o.fullscreen ^= 1;
                break;
            }
            if (cursor != option::LanguageRow)
                mark();
            sound(Sfx::Move);
        }
        break;
    }
    case Mode::Phone:
        progress(dy, phoneCount());
        if (cancel) {
            setMode(Mode::Playing);
            break;
        }
        if (ok) {
            int id = phone(cursor);
            if (id != room().id) {
                for (auto& item : world[id].items)
                    if (item.type == Object::Phone) {
                        enter(id, item.x, item.y);
                        sound(Sfx::Phone);
                        break;
                    }
            } else
                setMode(Mode::Playing);
        }
        break;
    case Mode::Map:
        if (cancel || in.tap(MapKey)) {
            setMode(previous, previous == Mode::Pause ? 1 : 0);
            break;
        }
        if (in.tap(BookKey)) {
            tab = 0;
            setMode(Mode::Journal);
            break;
        }
        if (ok) {
            cursor = room().id;
            break;
        }
        if (dx || dy) {
            int dir = dx ? (dx < 0 ? 0 : 1) : (dy < 0 ? 2 : 3);
            int target = world[cursor].exits[dir].target;
            if (target >= 0 && (run().visited & bit(target))) {
                cursor = target;
                sound(Sfx::Move);
            }
        }
        break;
    case Mode::Journal:
        if (cancel || in.tap(BookKey)) {
            setMode(previous, previous == Mode::Pause ? 2 : 0);
            break;
        }
        if (in.tap(MapKey)) {
            setMode(Mode::Map, room().id);
            break;
        }
        if (dx) {
            tab = 1 - tab;
            cursor = 0;
            sound(Sfx::Page);
        }
        progress(dy, tab ? 5 : MemoryCount);
        if (ok && tab &&
            (!cursor || (cursor == 4 ? (run().visited & bit(39)) : has(uint32_t(West) << (cursor - 1))))) {
            script = recalledStory(cursor);
            pageAt = 0;
            sub = cursor;
            setMode(Mode::Manual, 3);
        }
        break;
    case Mode::Manual:
        if (cursor == 3) {
            if (cancel || (ok && ++pageAt >= script.count))
                setMode(Mode::Journal, sub);
            else if (dx)
                pageAt = wrap(pageAt + dx, script.count);
        } else if (cancel || (ok && cursor == 2))
            setMode(Mode::Pause, 3);
        else
            progress(ok ? 1 : (dx ? dx : dy), 3);
        break;
    case Mode::Dying:
        if (modeTime > 1.36f || (modeTime > .48f && ok))
            restore();
        break;
    case Mode::Ending:
        if (modeTime > .35f && (ok || cancel || in.tap(Right))) {
            if (++pageAt >= script.count) {
                if (fromArchive)
                    setMode(Mode::Archive, ending);
                else
                    setMode(Mode::Credits);
            } else {
                modeTime = 0;
                sound(Sfx::Page);
            }
        }
        break;
    case Mode::Credits:
        if (modeTime > .45f && (ok || cancel))
            returnToTitle();
        break;
    case Mode::Archive:
        progress(dy, 4);
        if (dx) {
            tab ^= 1;
            sound(Sfx::Page);
        }
        if (in.tap(Dash) && tab && cursor < 3 && data.bestSeeds[cursor]) {
            custom = data.bestSeeds[cursor];
            setMode(Mode::Seed);
            sound(Sfx::Ok);
            break;
        }
        if (cancel)
            setMode(Mode::Title, 3);
        else if (ok && (cursor == 3 ? data.post != 0 : (data.endings & bit(cursor)) != 0))
            finish(cursor, true);
        break;
    default:
        break;
    }
}

void Game::play(Input in) {
    if (in.tap(Back)) {
        setMode(Mode::Pause);
        sound(Sfx::Move);
        return;
    }
    if (in.tap(MapKey)) {
        previous = Mode::Playing;
        setMode(Mode::Map, room().id);
        sound(Sfx::Page);
        return;
    }
    if (in.tap(BookKey)) {
        previous = Mode::Playing;
        tab = 0;
        setMode(Mode::Journal);
        sound(Sfx::Page);
        return;
    }
    if (!in.down(Retry)) {
        retryLatched = false;
        retryTime = 0;
    } else if (!retryLatched) {
        retryTime += Step;
        if (retryTime > .72f) {
            retryLatched = true;
            restore();
            return;
        }
    }
    ++run().ticks;
    if (freeze > 0) {
        fade(freeze);
        return;
    }
    playTime += Step;
    roomTime += Step;
    decay();
    if (win > 0) {
        fade(win);
        if (win == 0)
            talk(arenaStory(room().boss, true));
        return;
    }
    int before = room().id;
    move(in);
    if (mode != Mode::Playing || before != room().id)
        return;
    if (in.tap(Ring) && ring.cool <= 0 && p.stun <= 0)
        chime();
    if (mode != Mode::Playing || win > 0)
        return;
    if (in.tap(Use | Up | Down) && p.stun <= 0 && doorWait <= 0 && !in.tap(Jump)) {
        Target target = nearTarget();
        if (in.tap(Use) || (target.door == 2 && in.tap(Up)) || (target.door == 3 && in.tap(Down)))
            interact(target);
    }
    if (mode != Mode::Playing || before != room().id)
        return;
    disturbance();
    if (currentPair())
        relays();
    if (win > 0)
        return;
    hazards();
    if (fighting() && mode == Mode::Playing)
        boss();
}
void Game::decay() {
    fade(travel);
    fade(banner);
    fade(beat);
    fade(hintTime);
    fade(toastTime);
    fade(apparition);
    fade(signal);
    fade(doorWait);
    fade(homeTap);
    fade(flash);
    shake = std::max(0.f, shake - 21 * Step);
    fade(p.invul);
    fade(p.land);
    fade(p.cooldown);
    fade(p.stun);
    fade(p.drop);
    fade(ring.life);
    fade(ring.cool);
    fade(ring.reveal);
    if (homeTap <= 0)
        homeCount = 0;
    for (auto& v : particles) {
        if (v.life >= v.ttl)
            continue;
        v.life += Step;
        v.x += v.vx * Step;
        v.y += v.vy * Step;
        v.vx *= .983f;
        v.vy += Step * ((v.type == Fx::Note || v.type == Fx::Bubble) ? -25.f : v.type == Fx::Drops ? 225.f : 81.f);
    }
}
void Game::move(Input in) {
    auto& r = room();
    const auto& floors = r.floors;
    fade(p.buffer);
    fade(p.coyote);
    if (p.on >= 0) {
        auto& floor = floors[p.on];
        if (floor.kind == Kind::Echo && ring.reveal <= 0)
            p.on = -1;
        else {
            auto old = position(floor, roomTime - Step);
            auto now = position(floor, roomTime);
            p.x += now.x - old.x;
            p.y = now.y;
            p.coyote = .105f;
            p.airUsed = false;
            p.boostUsed = false;
        }
    }
    int dir = horizontal(in);
    if (dir && p.dashing <= 0 && p.stun <= 0)
        p.facing = dir;
    if (in.tap(Jump) && p.stun <= 0) {
        if (in.down(Down) && p.on >= 0 && floors[p.on].kind != Kind::Land) {
            p.drop = .165f;
            p.on = -1;
            p.coyote = 0;
            p.vy = 61;
            p.y += 2;
        } else
            p.buffer = .133f;
    }
    if (in.tap(Dash) && has(Boot) && p.stun <= 0 && !p.boostUsed && p.cooldown <= 0) {
        p.dashing = .15f;
        p.cooldown = .34f;
        p.boostUsed = true;
        p.vx = p.facing * 409.f;
        p.vy = 0;
        p.on = -1;
        p.coyote = 0;
        burst(p.x, p.y - 8, Fx::Dash, 10);
        sound(Sfx::Dash, p.x);
    }
    if (p.dashing > 0) {
        if (int(run().ticks) % 2 == 0)
            burst(p.x, p.y - 7, Fx::Dash, 2, 23);
        p.x += p.vx * Step;
        fade(p.dashing);
        if (p.dashing <= 0)
            p.vx = p.facing * 135.f;
    } else {
        bool leap = p.coyote > 0 || p.on >= 0;
        if (p.buffer > 0 && (leap || (has(Lung) && !p.airUsed)) && p.stun <= 0) {
            if (!leap)
                p.airUsed = true;
            p.vy = leap ? -302.f : -288.f;
            p.on = -1;
            p.coyote = 0;
            p.buffer = 0;
            p.land = 0;
            p.drop = 0;
            burst(p.x, p.y, leap ? Fx::Dust : Fx::Bubble, leap ? 5 : 13, 62);
            sound(leap ? Sfx::Jump : Sfx::Air, p.x);
        }
        if (p.stun <= 0)
            p.vx = toward(p.vx, dir * 133.f,
                          Step * (dir ? (p.on < 0 ? 1200.f : 1850.f) : (p.on < 0 ? 1330.f : 2000.f)));
        if (!in.down(Jump) && p.vy < -130 && p.stun <= 0)
            p.vy = -130;
        p.x += p.vx * Step;
        bool wasDown = p.on >= 0;
        if (wasDown) {
            auto f = position(floors[p.on], roomTime);
            if (p.x < f.x - 4 || p.x > f.x + floors[p.on].w + 4)
                p.on = -1;
        }
        float prev = p.y;
        if (p.on < 0) {
            p.vy = std::min(p.vy + Step * 785.f, 396.f);
            p.y += p.vy * Step;
            if (p.y < 30.f) {
                p.y = 30.f;
                p.vy = std::max(0.f, p.vy);
            }
            if (p.vy >= 0 && !p.drop) {
                int hit = -1;
                float top = 1000;
                for (int i = 0; i < floors.n; i++) {
                    auto& f = floors[i];
                    if (f.kind == Kind::Echo && ring.reveal <= 0)
                        continue;
                    auto pos = position(f, roomTime);
                    if (p.x < pos.x - 4 || p.x > pos.x + f.w + 4)
                        continue;
                    float lastY = f.kind == Kind::Lift ? position(f, roomTime - Step).y : pos.y;
                    if (prev <= lastY + .6f && p.y >= pos.y - .01f && pos.y < top) {
                        hit = i;
                        top = pos.y;
                    }
                }
                if (hit >= 0) {
                    p.on = hit;
                    p.y = top;
                    p.airUsed = p.boostUsed = false;
                    p.coyote = .105f;
                    if (p.vy >= 115) {
                        sound(Sfx::Land, p.x);
                        p.land = .105f;
                        burst(p.x, p.y, Fx::Dust, 5, 33);
                    }
                    p.vy = 0;
                }
            }
        }
        if (p.on >= 0) {
            if (std::abs(p.vx) > 15) {
                float old = p.gait;
                p.gait += std::abs(p.vx) * Step * .181f;
                if (int(old / Pi) != int(p.gait / Pi)) {
                    sound(Sfx::Step, p.x);
                    burst(p.x - 4 * p.facing, p.y - 1, Fx::Dust, 2, 11);
                }
                if (p.gait > 64 * Tau)
                    p.gait -= 64 * Tau;
            }
            const auto& f = floors[p.on];
            if (f.kind == Kind::Land && p.x > f.x + 12 && p.x < f.x + f.w - 12 && p.invul <= 0) {
                bool good = true;
                for (const Trap& t : r.traps) {
                    if (t.y != f.y)
                        continue;
                    if (t.type == Danger::Thorn && p.x > t.x - 10 && p.x < t.x + t.reach + 10)
                        good = false;
                    if ((t.type == Danger::Steam || t.type == Danger::Jaw) &&
                        std::abs(p.x - t.x) < t.reach * .5f + 12)
                        good = false;
                }
                if (good) {
                    p.safeX = p.x;
                    p.safeY = p.y;
                }
            }
        }
    }
    if (p.x < 5 || p.x > W - 5) {
        int side = p.x < W * .5f ? 0 : 1;
        p.x = side ? W - 5.f : 5.f;
        if (p.y >= Ground - 43 && p.y <= Ground + 5 && dir == (side ? 1 : -1) && doorWait <= 0) {
            if (r.exits[side].target >= 0)
                useDoor(side);
        }
    }
    if (p.y > Water + 5)
        hurt(-p.facing, true);
}
void Game::chime() {
    ++run().rings;
    ring = {p.x, p.y - 10, .78f, .88f, options().assist ? 8.f : 4.7f};
    burst(ring.x, ring.y, Fx::Note, 13, 88);
    sound(Sfx::Ring, p.x, sequence % 4);
    if (room().id == 39 && run().relics == bit(MemoryCount) - 1 && d2(p.x, p.y, 240, 135) < 28 * 28) {
        if (homeCount && homeTap > 0) {
            homeCount = 0;
            confirm(Question::Recall);
            return;
        }
        homeCount = 1;
        homeTap = 2.8f;
        message(Text{L"等我……", L"Wait for me..."}, 2.7f);
    }
    for (auto& t : room().traps) {
        if (t.type == Danger::Listener && hunter.time <= 0) {
            hunter = {float(t.x), float(t.y), p.x, p.y - 9, 2.65f};
            sound(Sfx::Maw, hunter.x);
        }
    }
    if (auto pair = currentPair()) {
        if (standing(pair->ax, pair->ay)) {
            ring.echo = sequence;
            sound(Sfx::Chord, p.x, sequence + 1);
            burst(p.x, p.y - 7, Fx::Note, 16);
            message(Text{L"留下残影，踩上青色踏板", L"Leave your echo behind. Stand on blue."}, 1.6f);
        } else if (standing(pair->bx, pair->by))
            message(Text{L"残影必须留在金色踏板上", L"Your echo must stay on the gold plate."});
    }
    auto k = currentKnot();
    if (!k)
        return;
    float range = options().assist ? 64.f : 47.f;
    if (d2(p.x, p.y - 10, float(k->x), float(k->y)) < sq(range)) {
        ++sequence;
        beat = .72f;
        shake = 1.6f;
        flash = .065f;
        sound(Sfx::Chord, float(k->x), sequence);
        burst(float(k->x), float(k->y), Fx::Spark, 23, 97);
        if (sequence == room().pattern.n)
            solve();
    } else {
        for (auto& knot : room().knots)
            if (d2(p.x, p.y - 10, float(knot.x), float(knot.y)) < sq(range)) {
                sound(Sfx::Wrong);
                message(Text{L"下一座铃桩正在发光", L"Look for the next glowing post."}, 1.2f);
                break;
            }
    }
}
void Game::relays() {
    if (!charged())
        return;
    auto pair = currentPair();
    if (!standing(pair->bx, pair->by))
        return;
    ring.echo = -1;
    ++sequence;
    beat = .68f;
    shake = 1.55f;
    flash = .061f;
    sound(Sfx::Chord, p.x, sequence + 3);
    burst(p.x, p.y - 4, Fx::Spark, 22, 94);
    if (sequence == room().pairs.n)
        solve();
    else
        message(Text{L"回声吻合。下一对踏板已亮起", L"Echo matched. The next pair is lit."}, 1.6f);
}
void Game::solve() {
    run().solved |= bit(room().id);
    mark();
    sound(Sfx::Seal);
    signal = 1.f;
    if (room().boss) {
        win = 1.15f;
        shake = 5;
        flash = .14f;
        p.invul = 2;
        burst(240, 125, Fx::Note, 67, 185);
        sound(Sfx::Win);
        run().hp = hpMax();
        attack = Attack{};
    } else if (room().id == 43 || room().id == 45)
        message(Text{L"封蜡已打开，取回邮戳", L"Seal broken. Collect the stamp."});
    else {
        message(room().id == 35 || room().id == 37
                    ? Text{L"锁链已松开，去扳动尽头的拉杆", L"Chain released. Pull the lever at the far end."}
                    : Text{L"封锁解除", L"Lock released"});
    }
}
void Game::interact(Target target) {
    if (!target)
        return;
    if (target.door >= 0) {
        useDoor(target.door);
        return;
    }
    const Item& it = *target.item;
    bool found = false;
    switch (it.type) {
    case Object::Phone: {
        run().hp = hpMax();
        mark();
        sound(Sfx::Phone);
        int index = 0;
        while (index < phoneCount() && phone(index) != room().id)
            ++index;
        setMode(Mode::Phone, index);
        break;
    }
    case Object::Memory:
        run().relics |= 1u << it.id;
        data.relics |= run().relics;
        mark();
        if (bits(run().relics) % 4 == 0)
            run().hp = hpMax();
        talk(foundStory(it.type, it.id, bits(run().relics)));
        found = true;
        break;
    case Object::Boot:
    case Object::Lung:
        give(it.type == Object::Boot ? Boot : Lung);
        talk(foundStory(it.type, 0, 0));
        found = true;
        teach(it.type == Object::Boot
                  ? Text{L"已获得冲刺。朝面向的方向快速移动",
                         L"Dash unlocked. Burst forward in the direction you face."}
                  : Text{L"已获得二段跳。在空中再次按跳跃", L"Double jump unlocked. Jump again in midair."},
              6);
        break;
    case Object::Bell:
        if (taken(it)) {
            talk(recalledStory(it.id == West ? 1 : it.id == East ? 2 : 3));
            break;
        }
        give(it.id);
        run().hp = hpMax();
        run().seen |= it.id;
        talk(foundStory(it.type, it.id, bits(run().flags & Bells)));
        found = true;
        sound(Sfx::Seal);
        break;
    case Object::Lever:
        if (!cleared()) {
            message(Text{L"拉杆被锁住了，先敲响所有铃桩", L"Lever locked. Ring at all the posts first."});
            sound(Sfx::Lock);
            break;
        }
        give(it.id);
        talk(foundStory(it.type, it.id, bits(run().flags & Fuses)));
        found = true;
        break;
    case Object::Stamp:
        if (!cleared()) {
            message(Text{L"先完成两对踏板", L"Complete both pairs of plates first."});
            sound(Sfx::Lock);
            break;
        }
        give(it.id);
        talk(foundStory(it.type, it.id, bits(run().flags & Stamps)));
        found = true;
        break;
    case Object::Letter:
        if (!cleared()) {
            message(Text{L"先避开复写员，解开信封", L"Evade the Copyist to break the seal."});
            sound(Sfx::Lock);
            break;
        }
        finish(3);
        break;
    case Object::Note:
    case Object::Home:
        talk(foundStory(it.type, it.id, bits(run().relics)));
        sound(Sfx::Page);
        break;
    case Object::Sever:
        confirm(Question::Sever);
        break;
    case Object::Signal:
        confirm(Question::Signal);
        break;
    }
    if (found) {
        sound(it.type == Object::Memory ? Sfx::Find : Sfx::Pickup, float(it.x));
        burst(float(it.x), float(it.y - 14), Fx::Spark, 36, 109);
        flash = .1f;
    }
}
void Game::useDoor(int dir) {
    const auto& d = room().exits[dir];
    if (d.target < 0)
        return;
    if (!open(d)) {
        message((d.need & Solved) && currentPair() ? Text{L"先让残影和自己分别踩住两块踏板",
                                                          L"Leave your echo on one plate and stand on the other."}
                                                   : requirement(d.need, run().flags));
        sound(Sfx::Lock);
        doorWait = 1.f;
        return;
    }
    auto& dest = world[d.target];
    int entry = dest.via(room().id);
    if (entry < 0)
        return;
    int x = entry == 0 ? 22 : entry == 1 ? W - 22 : dest.exits[entry].x;
    enter(d.target, x, dest.exits[entry].y);
    if (dir >= 2)
        sound(Sfx::Dash);
}
void Game::hurt(int direction, bool water) {
    if (win > 0 || mode != Mode::Playing)
        return;
    if (water) {
        burst(p.x, Water, Fx::Drops, 21, 125);
        sound(Sfx::Fall, p.x);
        p.x = p.safeX;
        p.y = p.safeY;
        p.vx = p.vy = p.dashing = p.stun = 0;
        p.on = -1;
        p.airUsed = false;
        p.boostUsed = false;
        p.coyote = .1f;
        p.drop = 0;
    }
    if (p.invul > 0 || p.dashing > 0)
        return;
    if (--run().hp <= 0) {
        die();
        return;
    }
    if (!water) {
        p.vx = direction * 104.f;
        p.vy = -112;
        p.on = -1;
        p.stun = .15f;
    }
    p.invul = options().assist ? 2.35f : 1.42f;
    shake = 3.4f;
    flash = .09f;
    freeze = .052f;
    burst(p.x, p.y - 11, Fx::Hit, 16, 104);
    sound(Sfx::Hurt, p.x);
}
void Game::die() {
    run().deaths++;
    run().hp = 0;
    mark();
    setMode(Mode::Dying);
    shake = 0;
    flash = 0;
    sound(Sfx::Death);
}
void Game::restore() {
    run().hp = hpMax();
    enter(run().room, run().spawnX, run().spawnY, false);
    sound(Sfx::Breath);
}
// These encounters can startle but never hurt or take control of the player.
void Game::disturbance() {
    int id = room().id;
    auto once = [&](int index, float x, float seconds, Sfx fx) {
        if (run().seen & bit(index))
            return;
        run().seen |= bit(index);
        apparition = seconds;
        sound(fx, x);
    };
    if (id == 0 && p.x > 277)
        once(18, 399, 1.25f, Sfx::Fall);
    if (id == 4 && p.x < 260)
        once(19, 212, 1.9f, Sfx::Maw);
    if (id == 10 && has(West) && p.y > 200)
        once(20, 63, 2.5f, Sfx::Breath);
    if (id == 20 && has(East) && p.y > 200)
        once(21, 360, 2.4f, Sfx::Phone);
    if (id == 27 && std::abs(p.x - 240) < 100)
        once(22, 230, 3.3f, Sfx::Maw);
    if (id == 30 && std::abs(p.x - 240) < 120)
        once(23, 270, 2.8f, Sfx::Page);
    if (id == 31 && p.x < 250)
        once(24, 110, 2.2f, Sfx::Train);
    if (id == 34 && p.x > 215)
        once(25, 214, 2.5f, Sfx::Breath);
    if (id == 39 && p.x > 274)
        once(26, 422, 2.1f, Sfx::Phone);
}
void Game::hazards() {
    const auto& r = room();
    auto collides = [&](float x, float y, float w, float h) {
        return p.x + 4.f > x && p.x - 4.f < x + w && p.y > y && p.y - 16 < y + h;
    };
    for (const auto& t : r.traps) {
        auto a = sample(t, roomTime);
        if (a.live && collides(a.x, a.y, a.w, a.h))
            hurt(p.x < a.x + a.w * .5f ? -1 : 1);
        if (t.type == Danger::Listener && hunter.time > 0) {
            float age = 2.65f - hunter.time;
            float u = clampf((age - .79f) * 3.86f, 0, 1);
            if (age > 1.37f)
                u = std::max(0.f, 1.f - (age - 1.37f) * .84f);
            hunter.x = t.x + (hunter.targetX - t.x) * u;
            hunter.y = t.y + (hunter.targetY - t.y) * u;
            if (age >= .79f && age <= 1.54f && collides(hunter.x - 10, hunter.y - 9, 20, 18))
                hurt(p.x < hunter.x ? -1 : 1);
            if (age < .79f && age + Step >= .79f)
                sound(Sfx::Crush, hunter.x);
            fade(hunter.time);
        }
    }
}
void Game::boss() {
    auto& a = attack;
    int id = room().boss;
    if (id == 5) {
        if (roomTime < 1.35f) {
            a.x = 240;
            a.y = 54;
            return;
        }
        float dx = p.x - a.x, dy = (p.y - 11) - a.y;
        float delta = std::sqrt(dx * dx + dy * dy);
        float speed = (options().assist ? 34.f : 54.f) + sequence * 9.f + (run().seed ? 9.f : 0.f);
        if (p.invul > 0)
            speed *= .35f;
        if (delta > 1) {
            a.x += dx * speed * Step / delta;
            a.y += dy * speed * Step / delta;
        }
        if (delta < 16.f && p.invul <= 0 && p.dashing <= 0) {
            hurt(p.x < a.x ? -1 : 1);
            a.x = 240;
            a.y = 54;
            sound(Sfx::Page);
        }
        return;
    }
    if (a.type == Event::None) {
        fade(a.delay);
        if (a.delay > 0)
            return;
        int kind = id;
        if (id == 4) {
            constexpr int cycle[] = {1, 3, 2, 1, 4, 3, 1, 2, 3};
            kind = cycle[attackNo % 9];
        } else if (id == 2 && attackNo % 3 == 2)
            kind = 4;
        else if (id == 3 && attackNo % 3 == 2)
            kind = 1;
        int dir = (attackNo % 2 == 0) ? 1 : -1;
        a.age = 0;
        a.tell = options().assist ? 1.44f : (run().seed ? .81f : .97f);
        a.x = p.x;
        a.y = p.y - 9;
        switch (kind) {
        case 1:
            a.type = Event::Roots;
            a.length = .54f;
            a.lane = sequence >= 2 ? 1 : 0;
            break;
        case 2:
            a.type = Event::Wave;
            a.length = 1.85f;
            a.x = dir > 0 ? -30.f : 510.f;
            a.speed = dir * 310.f;
            a.y = 204;
            break;
        case 3:
            a.type = Event::Rush;
            a.length = 1.68f;
            a.x = dir > 0 ? -55.f : 535.f;
            a.speed = dir * 410.f;
            a.y = p.y > 181 ? 202.f : p.y > 132 ? 147.f : 96.f;
            break;
        default:
            a.type = Event::Beam;
            a.length = .74f;
            a.y = clampf(p.y - 10, 69, 207);
            break;
        }
        sound(Sfx::Warn, a.x);
        ++attackNo;
    }
    a.age += Step;
    if (a.live()) {
        if (a.age - a.tell < Step) {
            sound(a.type == Event::Rush ? Sfx::Train : Sfx::Crush, 240);
            shake = std::max(shake, 2.1f);
        }
        bool collision = false;
        float px = a.pos(), py = p.y - 9;
        switch (a.type) {
        case Event::Roots:
            collision = std::abs(p.x - a.x) < 17 || (a.lane && std::abs(std::abs(p.x - a.x) - 103) < 14);
            break;
        case Event::Wave:
            collision = std::abs(p.x - px) < 17 && p.y > 188;
            break;
        case Event::Rush:
            collision = std::abs(p.x - (px - (a.speed > 0 ? 36 : -36))) < 55 && std::abs(py - a.y) < 22;
            break;
        case Event::Beam:
            collision = std::abs(py - a.y) < 17;
            break;
        default:
            break;
        }
        if (collision)
            hurt(p.x < px ? -1 : 1);
    }
    if (a.age >= a.tell + a.length) {
        a = Attack{};
        a.delay = (options().assist ? 1.22f : .79f) - (run().seed ? .18f : 0.f) - .04f * sequence;
    }
}
} // namespace tide
