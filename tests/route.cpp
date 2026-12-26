// Controller-only progression regression. The planner is a test target,
// never linked into SunkenBell. After planning, every key is replayed from a
// fresh title screen, without restoring planner snapshots in that playthrough.
#include "game.hpp"
#include <cmath>
#include <algorithm>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <queue>
#include <unordered_map>
#include <stdexcept>
#include <fstream>
#include <utility>

using namespace tide;
namespace {
void require(bool ok, const char* msg) {
    if (!ok)
        throw std::runtime_error(msg);
}
void step(Game& g, unsigned& last, unsigned now) {
    g.sounds.n = 0;
    g.tick({now, now & ~last});
    last = now;
}
// Only simulation fields needed during a navigation leg. Screen particles,
// sounds, UI timers and permanent out-of-room state do not affect movement.
struct Frame {
    Player p;
    Pulse q;
    Hunter h;
    Attack attack;
    Run run;
    float roomTime = 0, freeze = 0, doorWait = 0, win = 0;
    int attackNo = 0, seq = 0;
    Frame(const Game& g)
        : p(g.p), q(g.ring), h(g.hunter), attack(g.attack), run(g.run()), roomTime(g.roomTime), freeze(g.freeze),
          doorWait(g.doorWait), win(g.win), attackNo(g.attackNo), seq(g.sequence) {}
    void apply(Game& g) const {
        g.mode = Mode::Playing;
        g.p = p;
        g.ring = q;
        g.hunter = h;
        g.attack = attack;
        g.run() = run;
        g.roomTime = roomTime;
        g.freeze = freeze;
        g.doorWait = doorWait;
        g.win = win;
        g.attackNo = attackNo;
        g.sequence = seq;
    }
};
enum class GoalType { Door, Item, Knot, Imprint, StepOn };
struct Goal {
    GoalType type;
    int x, y, index;
    bool edge() const { return type == GoalType::Door && index < 2; }
    unsigned button() const { return type == GoalType::Knot || type == GoalType::Imprint ? Ring : Use; }
    bool near(const Game& g) const {
        if (g.p.stun > 0 || g.freeze > 0 || g.win > 0)
            return false;
        if (type == GoalType::Imprint)
            return g.ring.cool <= 0 && g.standing(x, y);
        if (type == GoalType::StepOn)
            return false;
        if (type == GoalType::Knot)
            return g.ring.cool <= 0 && d2(g.p.x, g.p.y, float(x), float(y)) < sq(42.f);
        if (g.doorWait > 0 || d2(g.p.x, g.p.y, float(x), float(y)) >= sq(21.f))
            return false;
        auto t = g.nearTarget();
        if (type == GoalType::Door)
            return t.door == index;
        if (g.room().items[index].type == Object::Home && g.p.on < 0)
            return false;
        return t.item == &g.room().items[index];
    }
    float heuristic(const Frame& a) const {
        float dx = std::abs(a.p.x - x), dy = a.p.y - y;
        float vertical = std::abs(dy) * (dy > 0 ? 1.27f : .52f);
        if (type == GoalType::Knot)
            vertical = std::max(0.f, vertical - 23);
        return (dx + vertical) * .84f + a.p.stun * 215;
    }
};
struct Node {
    Frame frame;
    unsigned keys;
    int parent, cost;
};
struct Candidate {
    float score;
    int index;
    bool operator<(const Candidate& rhs) const { return score > rhs.score; }
};
uint64_t fingerprint(const Frame& f, unsigned keys, int scale) {
    auto& p = f.p;
    uint64_t n = uint64_t(ir(p.x / (scale * 1.f))) + 128ull * uint64_t(ir((p.y + 180) / (scale * 1.f)));
    n = n * 16 + uint64_t(clampi(ir(p.vy / 58) + 6, 0, 15));
    n = n * 7 + uint64_t(clampi(ir(p.vx / 76) + 3, 0, 6));
    n = n * 2 + p.airUsed;
    n = n * 2 + p.boostUsed;
    n = n * 2 + int(p.on >= 0);
    n = n * 2 + int(p.coyote > 0);
    n = n * 2 + int(p.dashing > 0);
    n = n * 2 + int((keys & Jump) != 0);
    n = n * 5 + uint64_t(ir(f.q.cool * 4));
    n = n * 2 + int(p.stun > 0);
    n = n * 7 + uint64_t(ir(std::min(1.42f, p.invul) * 3));
    return n * 64 + (int(f.roomTime * 2.2f) & 63);
}
constexpr int ActionTicks = 18;
using Path = std::vector<unsigned>;
struct Planner {
    Game game{};
    Path plan;
    unsigned last = 0;
    bool verbose = false, minimal = false, english = false;
    int searched = 0, worst = 0;
    void print() const {
        auto& a = game.run();
        std::printf("Room %02d  at %3d %3d | hp:%d flags:%u relics:%d t:%llu seq:%d deaths:%u\n", a.room,
                    ir(game.p.x), ir(game.p.y), a.hp, a.flags, bits(a.relics),
                    static_cast<unsigned long long>(a.ticks), game.sequence, a.deaths);
        std::fflush(stdout);
    }
    void send(unsigned key = 0) {
        step(game, last, key);
        plan.push_back(key);
    }
    void release(int ticks = 1) {
        while (ticks-- > 0)
            send();
    }
    void tap(unsigned key) {
        if (last & key)
            release();
        send(key);
        release();
    }
    void dismiss() {
        if (game.win > 0)
            for (int n = 0; game.mode == Mode::Playing && game.win > 0 && n < 200; n++)
                release();
        if (game.mode == Mode::Talk) {
            release(19);
            tap(Back);
        }
        require(game.mode == Mode::Playing, "The game should be playable here");
    }
    Path search(const Goal& goal, int limit, int quantum) {
        Game sim = game;
        int id = game.room().id;
        int next = goal.type == GoalType::Door ? game.room().exits[goal.index].target : -1;
        int hp = game.run().hp;
        std::vector<Node> list;
        list.reserve(3000);
        std::priority_queue<Candidate> work;
        std::unordered_map<uint64_t, int> best;
        list.push_back({Frame(game), last, -1, 0});
        work.push({0.f, 0});
        int attempts = 0;
        auto path = [&](int idx, unsigned keys, int time, bool action) {
            Path out;
            out.reserve(1600);
            if (action)
                out.push_back((keys & (Left | Right | Jump)) | goal.button());
            out.insert(out.end(), time, keys);
            while (idx > 0) {
                out.insert(out.end(), ActionTicks, list[idx].keys);
                idx = list[idx].parent;
            }
            std::reverse(out.begin(), out.end());
            searched += attempts;
            worst = std::max(worst, attempts);
            return out;
        };
        while (!work.empty() && attempts++ < limit) {
            int index = work.top().index;
            work.pop();
            auto n = list[index];
            if (n.cost > 1200)
                continue;
            int sign = n.frame.p.x < goal.x ? 1 : -1;
            for (int dir : {sign, 0, -sign}) {
                unsigned direction = dir < 0 ? Left : dir > 0 ? Right : 0u;
                unsigned actions[] = {0u, Jump, Dash, Jump | Down};
                for (unsigned move : actions) {
                    if (move == Dash && (!game.has(Boot) || n.frame.p.boostUsed || n.frame.p.cooldown > 0 || !dir))
                        continue;
                    if (move == (Jump | Down) &&
                        (n.frame.p.on < 0 || game.room().floors[n.frame.p.on].kind == Kind::Land ||
                         (n.keys & Jump)))
                        continue;
                    if (move == Jump && n.frame.p.on < 0 && n.frame.p.vy >= 0 &&
                        (!game.has(Lung) || n.frame.p.airUsed) && n.frame.p.coyote <= 0)
                        continue;
                    unsigned keys = direction | move, prior = n.keys;
                    n.frame.apply(sim);
                    bool valid = true;
                    for (int j = 1; j <= ActionTicks; j++) {
                        step(sim, prior, keys);
                        if (sim.run().room != id) {
                            if (sim.run().room == next)
                                return path(index, keys, j, false);
                            valid = false;
                            break;
                        }
                        if (sim.mode != Mode::Playing || sim.run().hp <= 0) {
                            valid = false;
                            break;
                        }
                        if (goal.type == GoalType::StepOn) {
                            if (sim.sequence > game.sequence)
                                return path(index, keys, j, false);
                            if (!sim.charged()) {
                                valid = false;
                                break;
                            }
                        }
                        if (!goal.edge() && goal.near(sim)) {
                            unsigned act = (keys & (Left | Right | Jump)) | goal.button();
                            step(sim, prior, act);
                            if ((goal.type == GoalType::Imprint && sim.charged()) ||
                                (goal.type == GoalType::Knot && sim.sequence > game.sequence) ||
                                (goal.type == GoalType::Item && sim.mode != Mode::Playing &&
                                 sim.mode != Mode::Dying) ||
                                (goal.type == GoalType::Door && sim.run().room == next))
                                return path(index, keys, j, true);
                            valid = false;
                            break;
                        }
                    }
                    if (!valid)
                        continue;
                    Frame f(sim);
                    int cost = n.cost + ActionTicks;
                    if (n.frame.run.hp > f.run.hp)
                        cost += 83;
                    auto k = fingerprint(f, keys, quantum);
                    auto found = best.find(k);
                    if (found != best.end() && found->second <= cost)
                        continue;
                    best[k] = cost;
                    int child = int(list.size());
                    list.push_back({f, keys, index, cost});
                    float score = cost + goal.heuristic(f) * 1.39f + (hp - f.run.hp) * 41;
                    if (goal.type == GoalType::Knot)
                        score += f.q.cool * 18;
                    work.push({score, child});
                }
            }
        }
        return {};
    }
    void reach(Goal target) {
        dismiss();
        bool echo = false;
        for (auto& f : game.room().floors)
            if (f.kind == Kind::Echo)
                echo = true;
        if (echo && target.type != GoalType::StepOn && !game.currentPair() && game.ring.reveal < 1.1f &&
            !game.ring.cool && game.p.stun <= 0) {
            auto seq = game.sequence;
            tap(Ring);
            if (target.type == GoalType::Knot && seq != game.sequence) {
                dismiss();
                return;
            }
        }
        auto route = search(target, 4400, 13);
        if (route.empty()) {
            if (verbose) {
                std::printf("Expanding search in room %02d for goal %d x%03d y%03d\n", game.room().id,
                            int(target.type), target.x, target.y);
                std::fflush(stdout);
            }
            route = search(target, 70000, 10);
        }
        if (route.empty()) {
            print();
            std::printf("Unreached goal %d #%d at %d, %d\n", int(target.type), target.index, target.x, target.y);
            throw std::runtime_error("Movement planner could not get to this target");
        }
        for (auto key : route)
            send(key);
        if (verbose)
            print();
    }
    void solve() {
        while (game.currentPair()) {
            int before = game.sequence;
            auto points = *game.currentPair();
            reach({GoalType::Imprint, points.ax, points.ay, before});
            require(game.charged(), "First pad did not hold the echo");
            reach({GoalType::StepOn, points.bx, points.by, before});
            require(game.sequence > before, "Second pad did not latch");
        }
        while (game.currentKnot()) {
            auto k = *game.currentKnot();
            int seq = game.sequence;
            reach({GoalType::Knot, k.x, k.y + 10, game.room().pattern[seq]});
            require(game.sequence > seq, "Sound missed the knot in replay");
        }
        dismiss();
    }
    void go(int room) {
        solve();
        int dir = game.room().via(room);
        require(dir >= 0, "Room not adjacent");
        auto& e = game.room().exits[dir];
        require(game.open(e), "Gate unexpectedly closed");
        reach({GoalType::Door, dir == 0 ? 4 : dir == 1 ? W - 4 : e.x, e.y, dir});
        require(game.run().room == room, "No transition after replay");
        dismiss();
    }
    void take(Object what) {
        if (minimal && what == Object::Memory)
            return;
        auto& room = game.room();
        for (int i = 0; i < room.items.n; i++) {
            auto& it = room.items[i];
            if (it.type != what)
                continue;
            reach({GoalType::Item, it.x, it.y, i});
            if (what == Object::Phone) {
                require(game.mode == Mode::Phone, "Phone not active");
                return;
            }
            if (what == Object::Sever || what == Object::Signal) {
                require(game.mode == Mode::Confirm, "Bad ending prompt");
                return;
            }
            if (what == Object::Home) {
                dismiss();
                return;
            }
            if (what == Object::Letter) {
                require(game.mode == Mode::Ending && game.ending == 3, "Epilogue failed");
                return;
            }
            require(game.taken(it), "Requested item not collected");
            dismiss();
            return;
        }
        require(false, "Item not found in room");
    }
    void call(int id) {
        take(Object::Phone);
        int n = 0;
        while (game.phone(game.cursor) != id && n++ < 8)
            tap(Down);
        tap(Use);
        dismiss();
        require(game.room().id == id, "Wrong phone");
    }
    void east() {
        go(13);
        go(14);
        take(Object::Memory);
        go(15);
        go(16);
        take(Object::Lung);
        go(17);
        go(18);
        go(19);
        go(20);
        take(Object::Bell);
        go(21);
        take(Object::Memory);
        go(22);
        go(13);
        go(2);
    }
    void west() {
        go(3);
        go(4);
        take(Object::Memory);
        go(5);
        go(6);
        take(Object::Boot);
        go(7);
        go(8);
        go(9);
        go(10);
        take(Object::Bell);
        go(11);
        take(Object::Memory);
        go(12);
        go(3);
        go(2);
    }
    void campaign(unsigned seed, bool reverse) {
        game.init({}, seed ? seed : 261226, 12122);
        if (english) {
            // Changing the language is itself part of the verified input tape.
            for (int i = 0; i < 3; ++i)
                tap(Down);
            tap(Use);
            tap(Right);
            tap(Back);
            for (int i = 0; i < 3; ++i)
                tap(Up);
            require(game.mode == Mode::Title && game.english(), "Could not enter English mode");
        }
        if (seed) {
            tap(Down);
            tap(Use);
            tap(Use);
        } else
            tap(Use);
        dismiss();
        require(game.run().seed == seed, "Wrong seed");
        go(1);
        take(Object::Memory);
        go(2);
        if (reverse) {
            east();
            west();
        } else {
            west();
            east();
        }
        if (!minimal) {
            call(6);
            go(23);
            take(Object::Memory);
            go(6);
            call(16);
            go(25);
            take(Object::Memory);
            go(16);
            call(2);
        }
        go(1);
        go(24);
        go(28);
        if (!minimal) {
            go(27);
            take(Object::Memory);
            go(26);
            take(Object::Memory);
            go(27);
            go(28);
        }
        go(29);
        go(30);
        take(Object::Memory);
        go(31);
        take(Object::Memory);
        go(32);
        go(33);
        take(Object::Bell);
        call(2);
        go(34);
        take(Object::Memory);
        go(36);
        go(35);
        solve();
        take(Object::Lever);
        go(36);
        go(37);
        solve();
        take(Object::Lever);
        go(36);
        go(38);
        go(39);
        if (!minimal)
            take(Object::Home);
    }
    void confirm(int which) {
        tap(Left);
        tap(Use);
        require(game.mode == Mode::Ending && game.ending == which, "Unexpected ending");
        for (int i = 0; i < 3; i++) {
            release(49);
            tap(Use);
        }
        require(game.mode == Mode::Credits, "Epilogue incomplete");
        release(62);
        tap(Use);
        require(game.mode == Mode::Title, "Did not return to title");
    }
    void run(unsigned seed, bool reverse) {
        campaign(seed, reverse);
        if (minimal) {
            take(Object::Signal);
            confirm(0);
            Game replay;
            replay.init({}, seed ? seed : 261226, 12122);
            unsigned prev = 0;
            for (unsigned key : plan)
                step(replay, prev, key);
            require(replay.english() == english && replay.mode == Mode::Title && replay.data.endings == 1 &&
                        replay.data.wins == 1 && !replay.run().relics && !replay.run().assisted &&
                        replay.hpMax() == 4,
                    "No-relic playthrough failed");
            std::printf("Seed %06u %s-first, no relics, default health, title to credits, %zu input ticks.\n",
                        seed, reverse ? "east" : "west", plan.size());
            return;
        }
        release(122);
        tap(Ring);
        release(120);
        tap(Ring);
        require(game.mode == Mode::Confirm && game.question == Question::Recall, "Home signal failed");
        confirm(2);
        tap(Use);
        dismiss();
        take(Object::Sever);
        confirm(1);
        tap(Use);
        dismiss();
        take(Object::Signal);
        confirm(0);
        tap(Use);
        dismiss();
        go(38);
        go(36);
        call(41);
        go(40);
        go(43);
        solve();
        take(Object::Stamp);
        go(40);
        go(41);
        go(42);
        go(45);
        solve();
        take(Object::Stamp);
        go(44);
        solve();
        take(Object::Letter);
        for (int i = 0; i < 4; i++) {
            release(49);
            tap(Use);
        }
        require(game.mode == Mode::Credits, "Post office letter not finished");
        release(70);
        tap(Use);
        Game replay;
        replay.init({}, seed ? seed : 261226, 12122);
        unsigned prev = 0;
        for (unsigned key : plan)
            step(replay, prev, key);
        require(replay.english() == english && replay.mode == Mode::Title && replay.data.endings == 7 &&
                    replay.data.wins == 3,
                "Replay did not reach all three endings");
        require(bits(replay.run().visited) == RoomCount && bits(replay.run().relics) == MemoryCount,
                "Not all rooms and relics visited");
        require(replay.run().flags == 2047 && replay.data.post == 1 && replay.run().ticks == game.run().ticks &&
                    replay.run().seed == seed,
                "Replay progression mismatch");
        require(!replay.run().assisted, "Assist mode enabled in replay");
        std::printf("Seed %06u %s-first. %zu input ticks replayed, %d search nodes (max %d per target), %u "
                    "deaths, all 46 rooms, 12 relics, 3 endings and the post office.\n",
                    seed, reverse ? "east" : "west", plan.size(), searched, worst, replay.run().deaths);
    }
};
void help() {
    std::puts("tide_route - find and replay a complete unassisted run using game input\n"
              "Usage: tide_route --verify [--east] [--english] [--minimal] [--seed N] [--verbose] [--save PATH]\n"
              "  --verify    Test the whole game from title to credits and all endings\n"
              "  --english   Switch to English via Settings before starting\n"
              "  --east      Collect double jump first (default: dash first)\n"
              "  --seed N    0 for story, 1..999999 for a remixed dive\n"
              "  --minimal   Skip relics and optional rooms, complete one ending\n"
              "  --verbose   Print player position after each navigation goal\n"
              "  --save PATH Write the replay as little-endian 32-bit input masks\n"
              "  -h, --help  Print this help\n"
              "Example: tide_route --verify --seed 261226 --east\n"
              "Exit 0 on success, 1 if no route was found, 2 on invalid arguments.");
}
} // namespace
int main(int argc, char** argv) {
    if (argc == 1) {
        help();
        return 0;
    }
    try {
        bool east = false, verify = false;
        unsigned seed = 0;
        std::string output;
        Planner p;
        for (int j = 1; j < argc; j++) {
            std::string key = argv[j];
            if (key == "--help" || key == "-h") {
                help();
                return 0;
            } else if (key == "--verify")
                verify = true;
            else if (key == "--seed" && j + 1 < argc) {
                char* end = nullptr;
                long value = std::strtol(argv[++j], &end, 10);
                if (*end || value < 0 || value > 999999) {
                    help();
                    return 2;
                }
                seed = unsigned(value);
            } else if (key == "--english")
                p.english = true;
            else if (key == "--minimal")
                p.minimal = true;
            else if (key == "--verbose")
                p.verbose = true;
            else if (key == "--save" && j + 1 < argc)
                output = argv[++j];
            else if (key == "--east")
                east = true;
            else {
                help();
                return 2;
            }
        }
        if (!verify) {
            help();
            return 2;
        }
        p.run(seed, east);
        if (!output.empty()) {
            std::ofstream file(output, std::ios::binary);
            require(bool(file), "Output creation failed");
            for (unsigned key : p.plan)
                for (int j = 0; j < 4; j++)
                    file.put(char(key >> (8 * j)));
            require(bool(file), "Replay write failed");
        }
    } catch (const std::exception& err) {
        std::fprintf(stderr, "%s\n", err.what());
        return 1;
    }
    return 0;
}
