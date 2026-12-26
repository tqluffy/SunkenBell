#include "world.hpp"
#include <initializer_list>

namespace tide {
const int Phones[TelCount] = {2, 6, 10, 16, 20, 28, 33, 36, 41};
const int Relics[MemoryCount] = {1, 4, 11, 23, 14, 21, 25, 27, 26, 30, 31, 34};
const Text ZoneNames[] = {Text{L"雾汀渡口", L"Wuting Pier"},       Text{L"倒生温室", L"Inverted Garden"},
                          Text{L"余烬机房", L"Ember Works"},       Text{L"无声街市", L"Silent Market"},
                          Text{L"逆潮钟楼", L"Tide Tower"},        Text{L"潮上", L"Above the Tide"},
                          Text{L"死信邮局", L"Dead Letter Office"}};
const Text BossNames[] = {Text{},
                          Text{L"缝嘴花母", L"Stitchmouth"},
                          Text{L"喘息炉心", L"Furnace Heart"},
                          Text{L"白灯游列", L"Pale Express"},
                          Text{L"万口之钟", L"Bell of Mouths"},
                          Text{L"复写员", L"The Copyist"}};

Location position(const Platform& p, float t) {
    float s = p.travel ? (.5f - .5f * std::cos(t * Tau / p.period)) * p.travel : 0;
    return {p.x + (p.kind == Kind::Drift ? s : 0), p.y + (p.kind == Kind::Lift ? s : 0)};
}

// All coordinates are in screen pixels. The y of an item or exit is the
// surface where a visitor stands. A knot stores the centre of its bell.
namespace {
struct Builder {
    World& world;
    Room* r = nullptr;
    void room(int n, int x, int y, Zone z, int motif, Text name) {
        r = &world.rooms[n];
        *r = Room{};
        r->id = n;
        r->col = x;
        r->row = y;
        r->zone = z;
        r->motif = motif;
        r->name = name;
    }
    void land(int x, int end, int y = Ground) { r->floors.add({x, y, end - x, Kind::Land, 0, 1}); }
    void ends(int left, int right) {
        land(0, left);
        land(right, W);
    }
    void bar(int x, int y, int w) { r->floors.add({x, y, w, Kind::Grate, 0, 1}); }
    void veil(int x, int y, int w) { r->floors.add({x, y, w, Kind::Echo, 0, 1}); }
    void lift(int x, int y, int w, int dy, float t = 3.f) { r->floors.add({x, y, w, Kind::Lift, dy, t}); }
    void drift(int x, int y, int w, int dx, float t = 3.f) { r->floors.add({x, y, w, Kind::Drift, dx, t}); }
    void trap(Danger type, int x, int y, int width = 0, float phase = 0) {
        r->traps.add({x, y, type, width, phase});
    }
    void spike(int x, int w, int y = Ground) { trap(Danger::Thorn, x, y, w); }
    void mist(int x, int y, int w = 22, float phase = 0) { trap(Danger::Steam, x, y, w, phase); }
    void listen(int x, int y) { trap(Danger::Listener, x, y); }
    void moth(int x, int y, int d, float phase = 0) { trap(Danger::Wisp, x, y, d, phase); }
    void jaw(int x, int y, float phase = 0) { trap(Danger::Jaw, x, y, 24, phase); }
    void item(Object type, int x, int y, int id = 0) { r->items.add({x, y, type, id}); }
    void paper(int i, int x, int y) { item(Object::Memory, x, y, i); }
    void phone(int x) { item(Object::Phone, x, Ground); }
    void knot(int x, int y) { r->knots.add({x, y}); }
    void pair(int ax, int ay, int bx, int by) { r->pairs.add({ax, ay, bx, by}); }
    void order(std::initializer_list<int> seq, int boss = 0) {
        r->boss = boss;
        for (int step : seq)
            r->pattern.add(step);
    }
    void across(int a, int b, uint32_t forward = 0, uint32_t back = 0) {
        world.rooms[a].exits[1] = {b, W - 12, Ground, forward};
        world.rooms[b].exits[0] = {a, 12, Ground, back};
    }
    void shaft(int top, int x, int y, int bottom, int bx, int by, uint32_t down = 0, uint32_t up = 0) {
        world.rooms[top].exits[3] = {bottom, x, y, down};
        world.rooms[bottom].exits[2] = {top, bx, by, up};
    }
    void make() {
        using Z = Zone;
        using O = Object;
        using D = Danger;
        room(0, -1, 1, Z::Shore, 0, Text{L"失事浮桥", L"Broken Pier"});
        land(0, 164);
        land(202, 312, 202);
        land(354, W);
        bar(115, 174, 52);
        bar(184, 140, 66);
        item(O::Note, 220, 140, 0);
        room(1, 0, 1, Z::Shore, 1, Text{L"检票口", L"Ticket Gate"});
        ends(108, 354);
        veil(140, 198, 68);
        veil(244, 181, 78);
        bar(357, 142, 65);
        paper(0, 390, 142);
        item(O::Note, 64, Ground, 1);
        room(2, 0, 0, Z::Shore, 2, Text{L"中央总机", L"Switchboard"});
        land(0, W);
        bar(106, 177, 70);
        bar(199, 140, 82);
        bar(304, 177, 70);
        phone(157);
        item(O::Note, 329, Ground, 2);

        room(3, -1, 0, Z::Reed, 0, Text{L"绿雨廊桥", L"Rain Walk"});
        ends(105, 362);
        land(165, 299, 201);
        bar(288, 163, 67);
        bar(192, 126, 66);
        spike(211, 34, 201);
        item(O::Note, 394, Ground, 3);
        room(4, -2, 0, Z::Reed, 1, Text{L"育苗室", L"Nursery"});
        ends(74, 410);
        land(138, 217, 199);
        land(276, 349, 204);
        bar(60, 160, 58);
        veil(144, 122, 65);
        veil(246, 101, 64);
        paper(1, 278, 101);
        moth(242, 163, 103);
        room(5, -3, 0, Z::Reed, 2, Text{L"双生蕨", L"Twin Ferns"});
        ends(103, 372);
        land(199, 281, 207);
        veil(119, 175, 57);
        veil(301, 174, 58);
        knot(312, 154);
        knot(159, 155);
        order({0, 1});
        listen(232, 62);
        item(O::Note, 415, Ground, 4);
        room(6, -4, 0, Z::Reed, 3, Text{L"修枝人小屋", L"Pruner's Hut"});
        land(0, W);
        bar(107, 178, 61);
        bar(193, 143, 92);
        bar(315, 178, 54);
        item(O::Boot, 239, 143);
        phone(386);
        room(7, -5, 0, Z::Reed, 4, Text{L"断梁", L"Broken Span"});
        ends(149, 274);
        bar(63, 175, 73);
        bar(134, 136, 66);
        veil(249, 125, 58);
        moth(207, 187, 33);
        item(O::Note, 330, Ground, 5);
        room(8, -5, -1, Z::Reed, 5, Text{L"捕虫笼", L"Flytrap"});
        ends(122, 379);
        land(183, 269, 195);
        bar(98, 153, 60);
        veil(299, 173, 38);
        jaw(223, 195, .6f);
        knot(122, 135);
        order({0});
        spike(404, 26);
        room(9, -4, -1, Z::Reed, 6, Text{L"母株", L"Mother Plant"});
        land(0, W);
        bar(57, 174, 77);
        bar(208, 137, 67);
        bar(346, 174, 77);
        knot(93, 154);
        knot(241, 117);
        knot(386, 154);
        order({0, 2, 1, 0}, 1);
        room(10, -3, -1, Z::Reed, 7, Text{L"藤下病房", L"Vine Ward"});
        land(0, W);
        bar(116, 179, 77);
        bar(202, 146, 76);
        bar(289, 179, 77);
        item(O::Bell, 240, 146, West);
        phone(408);
        item(O::Note, 61, Ground, 6);
        room(11, -2, -1, Z::Reed, 8, Text{L"垂生水塔", L"Water Tower"});
        ends(89, 385);
        lift(128, 211, 56, -93, 3.8f);
        land(223, 280, 177);
        drift(302, 196, 42, 25, 2.6f);
        veil(204, 90, 63);
        paper(2, 237, 90);
        listen(341, 75);
        room(12, -1, -1, Z::Reed, 9, Text{L"排水间", L"Drain House"});
        land(0, 163);
        land(202, 285, 190);
        land(339, W);
        bar(246, 149, 68);
        bar(170, 110, 60);
        spike(85, 34);
        moth(310, 168, 39);

        room(13, 1, 0, Z::Kiln, 0, Text{L"煤灰甬道", L"Ash Tunnel"});
        land(0, 206);
        land(254, W);
        mist(137, Ground, 22, .4f);
        bar(189, 174, 81);
        bar(284, 133, 72);
        item(O::Note, 64, Ground, 7);
        room(14, 2, 0, Z::Kiln, 1, Text{L"汽阀阵列", L"Steam Valves"});
        ends(106, 380);
        land(162, 311, 203);
        mist(190, 203, 25);
        mist(268, 203, 23, 1.4f);
        bar(99, 160, 58);
        veil(180, 119, 62);
        bar(265, 93, 69);
        paper(4, 300, 93);
        room(15, 3, 0, Z::Kiln, 2, Text{L"换向井", L"Relay Shaft"});
        ends(97, 367);
        lift(131, 209, 66, -83, 3.5f);
        land(232, 297, 190);
        bar(282, 139, 63);
        veil(209, 92, 58);
        knot(165, 115);
        knot(316, 121);
        order({0, 1});
        listen(254, 56);
        room(16, 4, 0, Z::Kiln, 3, Text{L"潜具库", L"Gear Locker"});
        land(0, W);
        bar(103, 176, 67);
        bar(187, 141, 106);
        bar(305, 176, 66);
        item(O::Lung, 238, 141);
        phone(87);
        room(17, 5, 0, Z::Kiln, 4, Text{L"倒挂烟囱", L"Inverted Flue"});
        land(0, 183);
        land(240, W);
        bar(160, 134, 70);
        bar(275, 91, 93);
        mist(300, Ground, 31);
        item(O::Note, 73, Ground, 8);
        room(18, 5, -1, Z::Kiln, 5, Text{L"断齿轮", L"Broken Gear"});
        ends(83, 366);
        land(147, 212, 165);
        bar(291, 137, 58);
        veil(199, 82, 57);
        jaw(178, 165, 1.2f);
        knot(226, 64);
        order({0});
        room(19, 4, -1, Z::Kiln, 6, Text{L"红室", L"Red Room"});
        land(0, W);
        bar(57, 160, 74);
        bar(199, 124, 82);
        bar(349, 160, 74);
        knot(91, 140);
        knot(240, 104);
        knot(385, 140);
        order({2, 0, 1, 2, 1}, 2);
        room(20, 3, -1, Z::Kiln, 7, Text{L"旧广播室", L"Radio Room"});
        land(0, W);
        bar(132, 176, 58);
        bar(201, 141, 78);
        bar(286, 176, 60);
        item(O::Bell, 240, 141, East);
        phone(61);
        item(O::Note, 414, Ground, 9);
        room(21, 2, -1, Z::Kiln, 8, Text{L"铸字车间", L"Type Foundry"});
        ends(115, 366);
        land(208, 268, 185);
        drift(131, 145, 51, 134);
        veil(357, 86, 69);
        paper(5, 390, 86);
        moth(240, 157, 56, .65f);
        mist(70, Ground);
        room(22, 1, -1, Z::Kiln, 9, Text{L"冷却池", L"Cooling Pool"});
        ends(114, 365);
        bar(172, 171, 59);
        bar(283, 132, 60);
        veil(189, 75, 51);
        jaw(316, 132);
        item(O::Note, 68, Ground, 10);

        room(23, -4, 1, Z::Reed, 10, Text{L"标本暗房", L"Specimen Lab"});
        ends(135, 371);
        veil(241, 196, 38);
        bar(349, 117, 82);
        veil(198, 69, 58);
        moth(298, 145, 57);
        listen(112, 75);
        paper(3, 227, 69);
        room(24, 1, 1, Z::Deep, 0, Text{L"下潜竖井", L"Dive Shaft"});
        ends(94, 385);
        drift(139, 202, 60, 129, 4.f);
        bar(243, 131, 67);
        veil(136, 81, 68);
        knot(275, 111);
        knot(170, 61);
        order({0, 1});
        listen(389, 68);
        item(O::Note, 48, Ground, 11);
        room(25, 4, 1, Z::Kiln, 10, Text{L"熔盐槽", L"Salt Baths"});
        ends(90, 390);
        bar(209, 181, 55);
        veil(338, 111, 49);
        drift(179, 68, 55, 62);
        mist(414, Ground, 19, .8f);
        paper(6, 205, 68);
        jaw(238, 181);
        room(26, 3, 2, Z::Deep, 1, Text{L"戏台背面", L"Backstage"});
        land(0, 123);
        land(175, 264, 189);
        land(345, W);
        veil(51, 115, 53);
        bar(205, 70, 67);
        veil(347, 112, 56);
        paper(8, 237, 70);
        moth(260, 131, 117);
        listen(144, 64);
        room(27, 2, 2, Z::Deep, 2, Text{L"空座戏院", L"Empty Theatre"});
        ends(104, 378);
        land(187, 274, 163);
        bar(319, 96, 58);
        veil(160, 72, 53);
        paper(7, 184, 72);
        trap(D::Ray, 147, 166, 207, 1.1f);
        jaw(229, 163);
        room(28, 1, 2, Z::Deep, 3, Text{L"钟表铺", L"Clock Shop"});
        land(0, W);
        bar(87, 176, 74);
        bar(184, 136, 98);
        bar(319, 175, 67);
        phone(130);
        item(O::Note, 233, 136, 12);
        room(29, 0, 2, Z::Deep, 4, Text{L"放学路", L"Way Home"});
        ends(92, 402);
        bar(187, 154, 56);
        veil(335, 107, 50);
        lift(102, 131, 39, -63);
        knot(351, 87);
        knot(120, 57);
        order({1, 0});
        listen(258, 68);
        moth(284, 153, 49);
        room(30, -1, 2, Z::Deep, 5, Text{L"无声教室", L"Quiet Class"});
        land(0, 103);
        land(164, 316, 201);
        land(372, W);
        bar(56, 130, 77);
        bar(324, 136, 72);
        veil(207, 70, 62);
        paper(9, 240, 70);
        trap(D::Ray, 129, 166, 225);
        spike(215, 35, 201);
        room(31, -2, 2, Z::Deep, 6, Text{L"白线以外", L"Past the Line"});
        ends(129, 366);
        bar(224, 172, 49);
        veil(95, 99, 72);
        veil(277, 70, 52);
        knot(132, 79);
        knot(243, 152);
        order({1, 0});
        paper(10, 304, 70);
        listen(340, 71);
        room(32, -2, 3, Z::Deep, 7, Text{L"终点站", L"Terminus"});
        land(0, W);
        bar(61, 156, 58);
        bar(195, 107, 82);
        bar(356, 156, 58);
        knot(90, 136);
        knot(236, 87);
        knot(385, 136);
        order({0, 2, 1, 0, 2}, 3);
        room(33, -1, 3, Z::Deep, 8, Text{L"失物招领", L"Lost and Found"});
        land(0, W);
        bar(198, 145, 84);
        phone(126);
        item(O::Bell, 239, 145, Abyss);
        item(O::Note, 410, Ground, 13);

        room(34, 0, -1, Z::Tower, 0, Text{L"逆潮大厅", L"Tide Hall"});
        ends(114, 369);
        land(198, 274, 178);
        bar(87, 110, 67);
        bar(321, 112, 69);
        veil(207, 62, 68);
        paper(11, 240, 62);
        moth(243, 137, 104);
        room(35, -1, -2, Z::Tower, 1, Text{L"低音配重", L"Bass Weight"});
        ends(121, 377);
        bar(224, 171, 42);
        lift(329, 157, 52, -74, 3.2f);
        veil(86, 127, 63);
        veil(224, 70, 58);
        knot(118, 107);
        knot(252, 50);
        knot(353, 68);
        order({2, 0, 1});
        listen(183, 61);
        jaw(244, 171, .2f);
        item(O::Lever, 60, Ground, FuseL);
        room(36, 0, -2, Z::Tower, 2, Text{L"司铃台", L"Bell Deck"});
        land(0, W);
        bar(113, 159, 64);
        bar(196, 106, 88);
        bar(306, 159, 64);
        phone(70);
        item(O::Note, 402, Ground, 14);
        room(37, 1, -2, Z::Tower, 3, Text{L"高音配重", L"Treble Weight"});
        ends(103, 381);
        bar(193, 159, 66);
        bar(329, 101, 56);
        veil(96, 90, 57);
        knot(125, 70);
        knot(225, 139);
        knot(360, 81);
        order({0, 2, 1});
        trap(D::Ray, 124, 192, 242, 1.5f);
        moth(248, 101, 69);
        item(O::Lever, 419, Ground, FuseR);
        room(38, 0, -3, Z::Tower, 4, Text{L"钟腹", L"Inside the Bell"});
        land(0, W);
        bar(65, 153, 65);
        bar(201, 106, 77);
        bar(351, 153, 65);
        knot(98, 133);
        knot(240, 86);
        knot(383, 133);
        order({1, 0, 2, 1, 2, 0, 1}, 4);
        room(39, 0, -4, Z::Sky, 0, Text{L"潮汐天线", L"Antenna"});
        land(0, W);
        bar(132, 173, 56);
        bar(203, 135, 74);
        bar(291, 173, 56);
        item(O::Sever, 60, Ground);
        item(O::Signal, 420, Ground);
        item(O::Home, 240, 135);

        // The post office opens on the same save after a first ending.
        // Brass pressure plates are paired. The first needs a ringing echo,
        // the second needs a living diver. Another chime moves the echo.
        room(40, -5, 2, Z::Mail, 0, Text{L"退信窗口", L"Returns"});
        ends(118, 365);
        land(204, 276, 182);
        bar(318, 143, 66);
        veil(98, 101, 69);
        pair(350, 143, 135, 101);
        item(O::Note, 412, Ground, 15);
        room(41, -4, 2, Z::Mail, 1, Text{L"夜间投递", L"Night Mail"});
        land(0, W);
        bar(112, 172, 73);
        bar(202, 131, 74);
        bar(290, 172, 75);
        phone(241);
        item(O::Note, 95, Ground, 16);
        room(42, -3, 2, Z::Mail, 2, Text{L"称重间", L"Weigh Room"});
        ends(94, 381);
        bar(128, 169, 58);
        veil(278, 137, 51);
        bar(353, 84, 59);
        lift(202, 132, 48, -68, 3.6f);
        pair(156, 169, 384, 84);
        listen(73, 58);
        item(O::Note, 53, Ground, 15);
        room(43, -5, 3, Z::Mail, 3, Text{L"红墨档案", L"Red Archive"});
        ends(121, 373);
        bar(174, 143, 65);
        bar(299, 184, 53);
        veil(62, 94, 63);
        veil(311, 84, 59);
        pair(204, 143, 343, 84);
        pair(324, 184, 93, 94);
        trap(D::Ray, 130, 173, 169, 1.1f);
        item(O::Stamp, 407, Ground, RedStamp);
        room(44, -4, 3, Z::Mail, 4, Text{L"无人签收", L"Unclaimed"});
        land(0, W);
        bar(55, 149, 65);
        bar(205, 106, 70);
        bar(362, 149, 65);
        veil(131, 78, 46);
        veil(302, 78, 46);
        pair(85, 149, 394, 149);
        pair(240, 106, 144, 78);
        pair(394, 149, 85, 149);
        r->boss = 5;
        item(O::Letter, 240, Ground);
        room(45, -3, 3, Z::Mail, 5, Text{L"蓝墨档案", L"Blue Archive"});
        ends(110, 362);
        land(185, 274, 183);
        bar(84, 129, 60);
        bar(335, 123, 65);
        veil(201, 91, 73);
        pair(365, 123, 112, 129);
        pair(227, 183, 241, 91);
        listen(171, 60);
        jaw(142, 129, 1.13f);
        item(O::Stamp, 60, Ground, BlueStamp);

        across(0, 1);
        across(1, 24, Tools);
        shaft(2, 240, Ground, 1, 423, Ground);
        across(3, 2);
        across(4, 3);
        across(5, 4);
        across(6, 5, 0, Solved);
        across(7, 6, 0, Boot);
        shaft(8, 60, Ground, 7, 60, Ground, 0, Boot);
        across(8, 9, Solved);
        across(9, 10, Defeated);
        across(10, 11, West);
        across(11, 12);
        shaft(12, 401, Ground, 3, 59, Ground, 0, West);
        shaft(6, 60, Ground, 23, 60, Ground, Tools);
        across(2, 13);
        across(13, 14);
        across(14, 15);
        across(15, 16, Solved);
        across(16, 17, Lung);
        shaft(18, 412, Ground, 17, 329, 91, 0, Lung);
        across(19, 18, 0, Solved);
        across(20, 19, 0, Defeated);
        across(21, 20, 0, East);
        across(22, 21);
        shaft(22, 410, Ground, 13, 412, Ground, 0, East);
        shaft(16, 415, Ground, 25, 50, Ground, Tools);
        shaft(24, 426, Ground, 28, 349, Ground, Solved);
        across(28, 27);
        across(27, 26);
        across(29, 28);
        across(30, 29, 0, Solved);
        across(31, 30);
        shaft(31, 60, Ground, 32, 44, Ground, Solved);
        across(32, 33, Defeated);
        shaft(30, 397, Ground, 33, 327, Ground, Abyss, Abyss);
        shaft(34, 50, Ground, 2, 240, 140, 0, Bells);
        across(12, 34, Bells, West);
        across(34, 22, East, Bells);
        shaft(36, 240, Ground, 34, 415, Ground);
        across(35, 36);
        across(36, 37);
        shaft(38, 36, Ground, 36, 240, 106, 0, Fuses);
        shaft(39, 162, Ground, 38, 439, Ground, 0, Defeated);
        shaft(23, 421, Ground, 41, 390, Ground, Post, Post);
        across(40, 41);
        across(41, 42);
        shaft(40, 58, Ground, 43, 52, Ground, Solved);
        shaft(42, 429, Ground, 45, 427, Ground, Solved);
        across(43, 44, Stamps);
        across(44, 45, 0, Stamps);
    }
};
} // namespace

void World::build(uint32_t runSeed) {
    seed = runSeed;
    Builder b{*this};
    b.make();
    if (!seed)
        return;
    // Remix the architecture within each room but keep the overworld graph
    // and ability dependencies intact. Each room has an independent RNG.
    for (Room& r : rooms) {
        if (r.id <= 2 || r.id == 39)
            continue;
        Dice rng{mix(seed * 71u + uint32_t(r.id))};
        if (rng.range(0, 1)) {
            r.mirrored = true;
            for (auto& p : r.floors) {
                p.x = W - p.x - p.w;
                if (p.kind == Kind::Drift)
                    p.travel = -p.travel;
            }
            for (auto& t : r.traps) {
                int width = t.type == Danger::Thorn || t.type == Danger::Ray ? t.reach : 0;
                t.x = W - t.x - width;
            }
            for (auto& s : r.items)
                s.x = W - s.x;
            for (auto& k : r.knots)
                k.x = W - k.x;
            for (auto& p : r.pairs) {
                p.ax = W - p.ax;
                p.bx = W - p.bx;
            }
            for (int j = 2; j < 4; j++)
                r.exits[j].x = W - r.exits[j].x;
        }
        for (auto& t : r.traps)
            t.phase += rng.unit() * 2.7f;
        if (r.boss && r.pattern.n) {
            for (int i = 0; i < r.pattern.n; i++) {
                int k;
                do {
                    k = rng.range(0, r.knots.n - 1);
                } while (i && k == r.pattern[i - 1]);
                r.pattern[i] = k;
            }
            if (r.boss == 4)
                r.pattern.add((r.pattern[r.pattern.n - 1] + 1) % 3);
        } else if (r.pattern.n > 1 && rng.range(0, 1)) {
            std::reverse(r.pattern.begin(), r.pattern.end());
        }
        if (r.traps.n > 0 && rng.range(0, 2) != 0) {
            r.traps.add(
                {rng.range(201, 275), rng.range(123, 172), Danger::Wisp, rng.range(47, 109), rng.unit() * 4.f});
        }
    }
}
} // namespace tide
