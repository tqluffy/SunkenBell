#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace tide {
constexpr int W = 480, H = 270, Ground = 218, Water = 244;
constexpr int MainRooms = 40, RoomCount = 46, MemoryCount = 12, TelCount = 9;
constexpr float Pi = 3.141592654f, Tau = Pi * 2.f;
constexpr float Step = 1.f / 120.f;
constexpr uint64_t bit(int i) {
    return uint64_t(1) << i;
}
inline uint32_t mix(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    return x ^ (x >> 16);
}
struct Dice {
    uint32_t seed;
    uint32_t get() {
        seed = seed * 1664525u + 1013904223u;
        return mix(seed);
    }
    int range(int a, int b) { return a + int(get() % uint32_t(b - a + 1)); }
    float unit() { return (get() >> 8) * (1.f / 16777216.f); }
};
inline float sq(float v) {
    return v * v;
}
inline float d2(float x, float y, float a, float b) {
    return sq(x - a) + sq(y - b);
}
constexpr int clampi(int v, int a, int b) {
    return v < a ? a : v > b ? b : v;
}
inline float clampf(float v, float a, float b) {
    return v < a ? a : v > b ? b : v;
}
inline int ir(float x) {
    return int(std::floor(x + .5f));
}

template <typename T, int N> struct List {
    T values[N]{};
    int n = 0;
    void add(const T& t) {
        if (n < N)
            values[n++] = t;
    }
    T& operator[](int i) { return values[i]; }
    const T& operator[](int i) const { return values[i]; }
    T* begin() { return values; }
    T* end() { return values + n; }
    const T* begin() const { return values; }
    const T* end() const { return values + n; }
};

enum class Zone : uint8_t { Shore, Reed, Kiln, Deep, Tower, Sky, Mail };
enum class Kind : uint8_t { Land, Grate, Echo, Lift, Drift };
enum class Object : uint8_t { Phone, Boot, Lung, Bell, Memory, Lever, Note, Sever, Signal, Home, Stamp, Letter };
enum class Danger : uint8_t { Thorn, Steam, Ray, Wisp, Listener, Jaw };
enum class Dir : int { Left = 0, Right = 1, Up = 2, Down = 3 };
enum Flag : uint32_t {
    Boot = 1,
    Lung = 2,
    West = 4,
    East = 8,
    Abyss = 16,
    FuseL = 32,
    FuseR = 64,
    Tools = Boot | Lung,
    Bells = West | East | Abyss,
    Fuses = FuseL | FuseR,
    Post = 128,
    RedStamp = 256,
    BlueStamp = 512,
    Stamps = RedStamp | BlueStamp,
    Letter = 1024,
    Solved = 2048,
    Defeated = 4096
};
struct Platform {
    int x, y, w;
    Kind kind;
    int travel; // signed distance to the other end of a moving platform
    float period;
};
struct Location {
    float x, y;
};
Location position(const Platform& b, float time);
struct Item {
    int x, y;
    Object type;
    int id;
};
struct Trap {
    int x, y;
    Danger type;
    int reach;
    float phase;
};
struct Knot {
    int x, y;
};
struct Pair {
    int ax, ay, bx, by;
};
struct Door {
    int target = -1, x = 0, y = Ground;
    uint32_t need = 0;
};
struct Room {
    int id = 0, col = 0, row = 0;
    const wchar_t* name = L"";
    Zone zone = Zone::Shore;
    int motif = 0; // principal landmark in the background
    Door exits[4]{};
    List<Platform, 20> floors;
    List<Item, 10> items;
    List<Trap, 12> traps;
    List<Knot, 5> knots;
    List<Pair, 4> pairs;
    int boss = 0; // 1..5
    List<int, 10> pattern;
    bool mirrored = false;
    int steps() const { return pattern.n + pairs.n; }
    const Door& exit(Dir d) const { return exits[int(d)]; }
    int via(int target) const {
        for (int i = 0; i < 4; i++)
            if (exits[i].target == target)
                return i;
        return -1;
    }
};
struct World {
    Room rooms[RoomCount]{};
    uint32_t seed = 0;
    void build(uint32_t runSeed);
    const Room& operator[](int i) const { return rooms[i]; }
};
extern const int Phones[TelCount];
extern const int Relics[MemoryCount];
extern const wchar_t* const ZoneNames[];
extern const wchar_t* const BossNames[];

inline int bits(uint64_t v) {
    int n = 0;
    while (v) {
        v &= v - 1;
        n++;
    }
    return n;
}
} // namespace tide
