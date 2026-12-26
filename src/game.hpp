#pragma once
#include "story.hpp"
#include <array>
#include <type_traits>

namespace tide {

enum Key : uint32_t {
    Left = 1,
    Right = 2,
    Up = 4,
    Down = 8,
    Jump = 16,
    Ring = 32,
    Dash = 64,
    Use = 128,
    MapKey = 256,
    BookKey = 512,
    Back = 1024,
    Retry = 2048,
    Full = 8192
};
namespace bind {
constexpr int Rows = 13, Columns = 3, Pad = 2, Reset = Rows, Exit = Rows + 1;
constexpr int X = 157, Width = 94, Y = 42, Height = 14, Footer = 228;
struct Action {
    Key key;
    Text title;
};
inline constexpr Action actions[Rows] = {{Left, {L"向左", L"Move left"}},
                                         {Right, {L"向右", L"Move right"}},
                                         {Up, {L"上行", L"Go up"}},
                                         {Down, {L"下行 / 穿下", L"Down / Drop"}},
                                         {Jump, {L"跳跃", L"Jump"}},
                                         {Ring, {L"敲铃", L"Ring"}},
                                         {Dash, {L"冲刺", L"Dash"}},
                                         {Use, {L"交互", L"Interact"}},
                                         {MapKey, {L"地图", L"Map"}},
                                         {BookKey, {L"日志", L"Dive log"}},
                                         {Retry, {L"按住重试", L"Hold to retry"}},
                                         {Back, {L"暂停", L"Pause"}},
                                         {Full, {L"全屏", L"Fullscreen"}}};
const wchar_t* name(int code, bool pad);
struct Layout {
    // Windows virtual-key codes in the first two columns. XInput button
    // positions are one-based, with trigger codes in the two unused bits.
    uint8_t keys[Rows][Columns] = {{'A', 37, 3},   {'D', 39, 4},  {'W', 38, 1},  {'S', 40, 2}, {32, 'Z', 13},
                                   {'J', 'X', 15}, {16, 'K', 16}, {'E', 13, 14}, {'M', 0, 6},  {9, 0, 10},
                                   {'R', 0, 9},    {27, 0, 5},    {122, 0, 0}};
    bool valid() const;
    uint32_t lookup(unsigned code, bool pad = false) const;
    const wchar_t* label(Key action, bool pad = false, int column = 0) const;
};
enum class Notice { None, Bound, Swap, Invalid, Device, Cleared, Default, NeedKey };
struct Editor {
    int column = 0, conflict = -1, pending = 0;
    bool waiting = false, reset = false;
    Notice notice = Notice::None;
    void clear() {
        int col = column;
        *this = Editor{};
        column = col;
    }
};
} // namespace bind
struct Input {
    uint32_t held = 0, pressed = 0;
    bool down(uint32_t k) const { return (held & k) != 0; }
    bool tap(uint32_t k) const { return (pressed & k) != 0; }
    int stepX() const { return int(tap(Right)) - int(tap(Left)); }
    int stepY() const { return int(tap(Down)) - int(tap(Up)); }
};
enum class Sfx : uint8_t {
    Step,
    Jump,
    Air,
    Land,
    Dash,
    Ring,
    Chord,
    Wrong,
    Find,
    Phone,
    Pickup,
    Seal,
    Lock,
    Hurt,
    Fall,
    Death,
    Maw,
    Warn,
    Crush,
    Train,
    Win,
    Move,
    Ok,
    Page,
    Breath,
    Finish
};
struct Sound {
    Sfx type;
    float pan;
    int pitch;
};
enum class Mode {
    Title,
    Continue,
    Confirm,
    Seed,
    Options,
    Bindings,
    Playing,
    Talk,
    Map,
    Journal,
    Pause,
    Phone,
    Dying,
    Ending,
    Archive,
    Manual,
    Credits,
    About
};
enum class Question { Replace, Exit, ToTitle, Sever, Signal, Recall };
enum class Event { None, Roots, Wave, Beam, Rush };
enum class Fx { Spark, Drops, Dash, Dust, Hit, Note, Bubble };
struct Particle {
    float x = 0, y = 0, vx = 0, vy = 0, life = 0, ttl = 0;
    Fx type = Fx::Spark;
    int variant = 0;
};
inline constexpr wchar_t Creator[] = L"风风风风风子";
inline constexpr wchar_t ContactMail[] = L"support@zhtianqi.cn";
inline constexpr wchar_t ContactWeb[] = L"https://zhtianqi.cn";
inline constexpr wchar_t ContactGitHub[] = L"https://github.com/tqluffy/SunkenBell";
struct Contact {
    Text label;
    const wchar_t* value;
    Text copied;
};
inline constexpr Contact Contacts[] = {
    {{L"邮箱", L"Email"}, ContactMail, {L"已复制邮箱地址", L"Email address copied"}},
    {{L"网页", L"Web"}, ContactWeb, {L"已复制网址", L"Web address copied"}},
    {{L"GitHub", L"GitHub"}, ContactGitHub, {L"已复制 GitHub 仓库地址", L"GitHub repository URL copied"}},
};
// Drawing and pointer handling use the same contact rows in both languages.
namespace contact {
constexpr int Count = int(std::size(Contacts));
constexpr int Left = 56, Width = 368, Top = 114, Height = 24, StepY = 27;
constexpr int LabelX = 68, ValueX = 129, CopyX = 401, ValueWidth = CopyX - ValueX - 8;
constexpr int rowY(int index) {
    return Top + index * StepY;
}
} // namespace contact

struct Settings {
    int32_t volume = 7, brightness = 2, assist = 0, shake = 1, clock = 0, fps120 = 0, fullscreen = 0;
};
struct Run {
    uint64_t visited = 0, solved = 0, phones = 0, ticks = 0, seen = 0;
    uint32_t active = 0, seed = 0, flags = 0, relics = 0, deaths = 0, rings = 0, assisted = 0;
    int32_t room = 0, spawnX = 64, spawnY = Ground, hp = 4;
};
struct Profile {
    Run runs[2]{};
    uint64_t records[2][3]{};
    uint32_t bestSeeds[3]{};
    uint32_t endings = 0, last = 0, relics = 0, wins = 0, post = 0;
    Settings opts{};
};
static_assert(std::is_trivially_copyable_v<Profile>);
bool validProfile(const Profile& profile);
struct Player {
    float x = 0, y = 0, vx = 0, vy = 0;
    int facing = 1, on = -1;
    float coyote = 0, buffer = 0, drop = 0, invul = 0, dashing = 0, cooldown = 0, stun = 0;
    float gait = 0, land = 0;
    bool airUsed = false, boostUsed = false;
    float safeX = 0, safeY = 0;
};
struct Pulse {
    float x = 0, y = 0, life = 0, cool = 0, reveal = 0;
    int echo = -1;
};
struct Hunter {
    float x = 0, y = 0, targetX = 0, targetY = 0, time = 0;
};
struct Attack {
    Event type = Event::None;
    float delay = 0, age = 0, tell = 0, length = 0, x = 0, y = 0, speed = 0;
    int lane = 0;
    bool live() const { return type != Event::None && age >= tell && age < tell + length; }
    float pos() const { return x + (age - tell) * speed; }
};
struct TrapState {
    float x = 0, y = 0, w = 0, h = 0, cycle = 0;
    bool live = false, warning = false;
};
TrapState sample(const Trap& trap, float time);
struct Target {
    const Item* item = nullptr;
    int door = -1;
    explicit operator bool() const { return item || door >= 0; }
};

struct Game {
    World world{};
    Profile data{};
    int slot = 0, selectedSlot = 0;
    int copyRequest = -1, copyStatus = 0;
    Mode mode = Mode::Title, previous = Mode::Title, returnPage = Mode::Title;
    Question question = Question::Replace;
    int cursor = 1, oldCursor = 0, page = 0, sub = 0, tab = 0;
    Script script{};
    int pageAt = 0, ending = -1;
    bool fromArchive = false, freshRecord = false;
    uint32_t daily = 100101, custom = 100101, entropy = 1337;
    bool quitting = false, dirty = false, pad = false, saveFailed = false, silent = false, retryLatched = false;
    float uiTime = 0, modeTime = 0, playTime = 0, roomTime = 0, freeze = 0;
    float shake = 0, flash = 0, travel = 0, banner = 0, hintTime = 0, toastTime = 0;
    float retryTime = 0, saveLight = 0, homeTap = 0, doorWait = 0;
    Language language = Language::Chinese;
    bool languageSaveFailed = false;
    Text hint, toast;
    bool english() const { return language == Language::English; }
    const wchar_t* tr(Text text) const { return text.in(language); }
    const wchar_t* tr(const wchar_t* zh, const wchar_t* en) const { return english() ? en : zh; }
    bind::Layout bindings{};
    bind::Editor editor{};
    bool controlsDirty = false, controlsFailed = false;
    bool closesOverlay(uint32_t assigned) const {
        return (assigned == MapKey && mode == Mode::Map) || (assigned == BookKey && mode == Mode::Journal) ||
               (assigned == Back && mode == Mode::Pause);
    }
    void editBindings(Input in);
    void captureButton(unsigned code, bool controller);
    void clearAlternate();
    const wchar_t* button(Key action) const { return bindings.label(action, pad); }
    Player p{};
    Pulse ring{};
    Hunter hunter{};
    Attack attack{};
    int sequence = 0, attackNo = 0, homeCount = 0;
    float beat = 0, win = 0, signal = 0, apparition = 0;
    Dice effects{12345};
    std::array<Particle, 192> particles{};
    unsigned particleIndex = 0;
    List<Sound, 24> sounds;

    const wchar_t* requestedContact() const {
        return mode == Mode::About && copyRequest >= 0 && copyRequest < contact::Count
                   ? Contacts[copyRequest].value
                   : nullptr;
    }
    Run& run() { return data.runs[slot]; }
    const Run& run() const { return data.runs[slot]; }
    const Room& room() const { return world[run().room]; }
    const Settings& options() const { return data.opts; }
    bool has(uint32_t f) const { return (run().flags & f) == f; }
    bool cleared() const { return (run().solved & bit(run().room)) != 0; }
    bool fighting() const { return room().boss && !cleared() && win <= 0; }
    bool open(const Door& d) const;
    bool taken(const Item& item) const;
    int hpMax() const { return 4 + bits(run().relics) / 4 + (options().assist ? 3 : 0); }
    int phone(int index) const;
    int phoneCount() const { return bits(run().phones); }
    int availableSlots() const { return int(data.runs[0].active + data.runs[1].active); }
    Text task() const;

    bool isPlayView() const;
    Target nearTarget() const;
    const Knot* currentKnot() const;
    const Pair* currentPair() const;
    bool charged() const { return currentPair() && ring.reveal > 0 && ring.echo == sequence; }
    bool standing(int x, int y) const { return p.on >= 0 && std::abs(p.x - x) <= 20 && std::abs(p.y - y) <= 4; }
    int totalRooms() const { return has(Post) ? RoomCount : MainRooms; }
    void relays();
    void init(const Profile& profile, uint32_t dailyKey, uint32_t randomSeed);
    void tick(Input in);
    uint32_t pointer(int x, int y, bool click);
    void enter(int id, int x, int y, bool announce = true);
    void start(int which, uint32_t seed);
    void resume(int which);
    void give(uint32_t flags) {
        run().flags |= flags;
        mark();
    }
    void mark() {
        dirty = true;
        saveLight = 1.2f;
    }
    void message(Text text, float duration = 2.f) {
        toast = text;
        toastTime = duration;
    }
    void teach(Text text, float duration = 5.f) {
        hint = text;
        hintTime = duration;
    }
    void sound(Sfx type, float x = 240, int pitch = 0);
    void burst(float x, float y, Fx type, int count, float speed = 55.f);
    void setMode(Mode m, int at = 0);
    void talk(const Script& text);
    void confirm(Question q);
    void finish(int id, bool replay = false);
    void menu(Input in);
    void play(Input in);
    void move(Input in);
    void chime();
    void interact(Target target);
    void useDoor(int d);
    void solve();
    void hurt(int direction, bool water = false);
    void die();
    void hazards();
    void boss();
    void decay();
    void restore();
    void disturbance();
    void wakeRoom(bool first);
    void returnToTitle();
    void progress(int delta, int count);
};
} // namespace tide
