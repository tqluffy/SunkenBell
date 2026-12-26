#include "game.hpp"

namespace tide {
namespace bind {
namespace {
struct NamedKey {
    int code;
    const wchar_t* label;
};
constexpr NamedKey special[] = {
    {1, L"Mouse 1"}, {2, L"Mouse 2"}, {4, L"Mouse 3"}, {5, L"Mouse 4"}, {6, L"Mouse 5"}, {8, L"Bksp"},
    {9, L"Tab"},     {13, L"Enter"},  {16, L"Shift"},  {17, L"Ctrl"},   {20, L"Caps"},   {27, L"Esc"},
    {32, L"Space"},  {33, L"PgUp"},   {34, L"PgDn"},   {35, L"End"},    {36, L"Home"},   {37, L"Left"},
    {38, L"Up"},     {39, L"Right"},  {40, L"Down"},   {45, L"Ins"},    {106, L"Num *"}, {107, L"Num +"},
    {109, L"Num -"}, {110, L"Num ."}, {111, L"Num /"}, {186, L";"},     {187, L"="},     {188, L","},
    {189, L"-"},     {190, L"."},     {191, L"/"},     {192, L"\x60"},  {219, L"["},     {220, L"\\"},
    {221, L"]"},     {222, L"'"},     {226, L"OEM102"}};
constexpr const wchar_t* padKeys[] = {L"-",    L"D-Up", L"D-Down", L"D-Left", L"D-Right", L"Menu",
                                      L"View", L"LS",   L"RS",     L"LB",     L"RB",      L"LT",
                                      L"RT",   L"A",    L"B",      L"X",      L"Y"};
constexpr const wchar_t* fkeys[] = {L"F1", L"F2", L"F3", L"F4",  L"F5",  L"F6",
                                    L"F7", L"F8", L"F9", L"F10", L"F11", L"F12"};
constexpr const wchar_t* numpad[] = {L"Num 0", L"Num 1", L"Num 2", L"Num 3", L"Num 4",
                                     L"Num 5", L"Num 6", L"Num 7", L"Num 8", L"Num 9"};
constexpr auto characters() {
    std::array<std::array<wchar_t, 2>, 128> out{};
    for (int i = 0; i < 128; i++)
        out[i][0] = wchar_t(i);
    return out;
}
constexpr auto letters = characters();
} // namespace
const wchar_t* name(int code, bool pad) {
    if (!code)
        return L"-";
    if (pad)
        return code >= 1 && code <= 16 ? padKeys[code] : nullptr;
    if ((code >= '0' && code <= '9') || (code >= 'A' && code <= 'Z'))
        return letters[code].data();
    if (code >= 96 && code <= 105)
        return numpad[code - 96];
    if (code >= 112 && code <= 123)
        return fkeys[code - 112];
    for (auto& key : special)
        if (key.code == code)
            return key.label;
    return nullptr;
}
bool Layout::valid() const {
    bool seen[2][256]{};
    for (int row = 0; row < Rows; row++) {
        if (!keys[row][0] || (!keys[row][Pad] && actions[row].key != Full))
            return false;
        for (int col = 0; col < Columns; col++) {
            unsigned code = keys[row][col];
            if (!code)
                continue;
            bool pad = col == Pad;
            if (!name(code, pad) || seen[pad][code])
                return false;
            if (code == (pad ? 5u : 27u) && actions[row].key != Back)
                return false;
            seen[pad][code] = true;
        }
    }
    return true;
}
uint32_t Layout::lookup(unsigned code, bool pad) const {
    if (!code)
        return 0;
    // Pause always has a safe way out, regardless of the edited layout.
    if (code == (pad ? 5u : 27u))
        return Back;
    for (int i = 0; i < Rows; i++) {
        if (pad ? keys[i][Pad] == code : keys[i][0] == code || keys[i][1] == code)
            return actions[i].key;
    }
    return 0;
}
const wchar_t* Layout::label(Key action, bool pad, int column) const {
    for (int i = 0; i < Rows; ++i)
        if (actions[i].key == action)
            return name(keys[i][pad ? Pad : column], pad);
    return L"-";
}
} // namespace bind

void Game::clearAlternate() {
    if (cursor >= bind::Rows || editor.column != 1)
        return;
    bindings.keys[cursor][1] = 0;
    editor.clear();
    editor.notice = bind::Notice::Cleared;
    controlsDirty = true;
    sound(Sfx::Ok);
}

void Game::captureButton(unsigned code, bool controller) {
    using namespace bind;
    if (mode != Mode::Bindings || !editor.waiting || cursor >= Rows)
        return;
    if (code == (controller ? 5u : 27u)) {
        editor.clear();
        sound(Sfx::Move);
        return;
    }
    if (controller != (editor.column == Pad)) {
        if (!controller && code == 2)
            editor.clear();
        else
            editor.notice = Notice::Device;
        return;
    }
    if (!controller && code == 46 && editor.column == 1) {
        clearAlternate();
        return;
    }
    if (!code || code > 255 || !name(int(code), controller)) {
        editor.notice = Notice::Invalid;
        return;
    }
    int conflict = -1, otherColumn = -1;
    for (int r = 0; r < Rows; r++)
        for (int c = 0; c < Columns; c++) {
            if ((c == Pad) == controller && bindings.keys[r][c] == code) {
                conflict = r;
                otherColumn = c;
            }
        }
    auto replacement = bindings;
    auto& target = replacement.keys[cursor][editor.column];
    if (conflict >= 0) {
        std::swap(target, replacement.keys[conflict][otherColumn]);
        // An empty secondary slot can take a primary only if another key
        // remains. Promote that key so no action becomes unreachable.
        if (!replacement.keys[conflict][0])
            std::swap(replacement.keys[conflict][0], replacement.keys[conflict][1]);
        if (!replacement.valid()) {
            editor.notice = Notice::NeedKey;
            editor.pending = 0;
            sound(Sfx::Wrong);
            return;
        }
        if (conflict != cursor && (editor.pending != int(code) || editor.notice != Notice::Swap)) {
            editor.conflict = conflict;
            editor.pending = int(code);
            editor.notice = Notice::Swap;
            sound(Sfx::Move);
            return;
        }
    } else
        target = uint8_t(code);
    if (!replacement.valid()) {
        editor.notice = Notice::Invalid;
        return;
    }
    bindings = replacement;
    controlsDirty = true;
    editor.clear();
    editor.notice = Notice::Bound;
    sound(Sfx::Ok);
}
void Game::editBindings(Input in) {
    using namespace bind;
    if (editor.waiting) {
        if (in.tap(Back))
            editor.clear();
        return;
    }
    bool cancel = in.tap(Back | Ring), ok = in.tap(Use | Jump);
    if (cancel && editor.reset) {
        editor.clear();
        return;
    }
    if (cancel || (ok && cursor == Exit)) {
        editor = {};
        setMode(Mode::Options, option::Controls);
        sound(Sfx::Move);
        return;
    }
    if (in.stepY() || in.stepX()) {
        editor.clear();
        if (in.stepY())
            progress(in.stepY(), Rows + 2);
        else if (cursor >= Rows)
            progress(cursor == Exit ? -1 : 1, Rows + 2);
        else {
            editor.column = (editor.column + in.stepX() + Columns) % Columns;
            sound(Sfx::Move);
        }
    }
    if (!ok)
        return;
    if (cursor == Reset) {
        if (editor.reset) {
            bindings = {};
            controlsDirty = true;
            editor.clear();
            editor.notice = Notice::Default;
        } else {
            editor.clear();
            editor.reset = true;
        }
    } else if (cursor < Rows) {
        editor.clear();
        editor.waiting = true;
    }
    sound(Sfx::Ok);
}
} // namespace tide
