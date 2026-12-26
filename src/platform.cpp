#include "platform.hpp"
#include <shlobj.h>
#include <mmsystem.h>
#include <xinput.h>
#include <atomic>
#include <vector>
#include <cstring>
#include <utility>
#include <process.h>

namespace tide {
namespace {
constexpr wchar_t Primary[] = L"\\profile.sav", Backup[] = L"\\profile.bak";
constexpr DWORD Magic = 0x314c4253, Format = 1;
// Explicitly serialised in little-endian order. No compiler padding, pointers
// or C++ object representations are written to the player's save.
struct Bytes {
    unsigned char bytes[512]{};
    size_t at = 0;
    bool reading = false;
    void field(uint32_t& v) {
        if (reading)
            v = 0;
        for (int i = 0; i < 4; i++) {
            if (reading)
                v |= uint32_t(bytes[at++]) << (8 * i);
            else
                bytes[at++] = static_cast<unsigned char>(v >> (8 * i));
        }
    }
    void field(int32_t& v) {
        uint32_t temp = uint32_t(v);
        field(temp);
        if (reading)
            v = int32_t(temp);
    }
    void field(uint64_t& v) {
        uint32_t low = uint32_t(v), high = uint32_t(v >> 32);
        field(low);
        field(high);
        if (reading)
            v = uint64_t(low) | (uint64_t(high) << 32);
    }
    void fields(Profile& p) {
        for (auto& r : p.runs) {
            field(r.visited);
            field(r.solved);
            field(r.phones);
            field(r.ticks);
            field(r.seen);
            field(r.active);
            field(r.seed);
            field(r.flags);
            field(r.relics);
            field(r.deaths);
            field(r.rings);
            field(r.assisted);
            field(r.room);
            field(r.spawnX);
            field(r.spawnY);
            field(r.hp);
        }
        for (auto& row : p.records)
            for (auto& ticks : row)
                field(ticks);
        for (auto& n : p.bestSeeds)
            field(n);
        field(p.endings);
        field(p.last);
        field(p.relics);
        field(p.wins);
        field(p.post);
        auto& s = p.opts;
        field(s.volume);
        field(s.brightness);
        field(s.assist);
        field(s.shake);
        field(s.clock);
        field(s.fps120);
        field(s.fullscreen);
    }
    uint32_t checksum() const {
        uint32_t result = 2166136261u;
        for (size_t i = 0; i < at; i++) {
            result ^= bytes[i];
            result *= 16777619u;
        }
        return result;
    }
    void pack(Profile p) {
        uint32_t tag = Magic, version = Format;
        field(tag);
        field(version);
        fields(p);
        uint32_t sum = checksum();
        field(sum);
    }
    bool unpack(Profile& target, DWORD length) {
        uint32_t tag = 0, version = 0, stored = 0;
        reading = true;
        at = 0;
        field(tag);
        field(version);
        if (tag != Magic || version != Format)
            return false;
        Profile p{};
        fields(p);
        uint32_t sum = checksum();
        field(stored);
        if (at != length || stored != sum || !validProfile(p))
            return false;
        target = p;
        return true;
    }
};
bool readSave(const std::wstring& path, Profile& target) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    Bytes b;
    DWORD length = 0;
    bool ok = ReadFile(file, b.bytes, sizeof(b.bytes), &length, nullptr) != FALSE;
    CloseHandle(file);
    return ok && b.unpack(target, length);
}
bool exists(const std::wstring& path) {
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}
} // namespace
Language languageForWindowsUI(LANGID uiLanguage) {
    return PRIMARYLANGID(uiLanguage) == LANG_CHINESE ? Language::Chinese : Language::English;
}

bool Storage::readLanguage(Language& language) const {
    if (dir.empty())
        return false;
    HANDLE file = CreateFileW((dir + L"\\language.txt").c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    char bytes[5]{};
    DWORD length = 0;
    bool ok = ReadFile(file, bytes, sizeof bytes, &length, nullptr) != FALSE;
    CloseHandle(file);
    if (!ok)
        return false;
    if (length && bytes[length - 1] == '\n')
        --length;
    if (length && bytes[length - 1] == '\r')
        --length;
    if (length != 2)
        return false;
    if (bytes[0] == 'e' && bytes[1] == 'n')
        language = Language::English;
    else if (bytes[0] == 'z' && bytes[1] == 'h')
        language = Language::Chinese;
    else
        return false;
    return true;
}

namespace {
bool writePreference(const std::wstring& dir, const wchar_t* name, const void* data, DWORD length) {
    if (dir.empty())
        return false;
    if (!CreateDirectoryW(dir.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return false;
    const auto path = dir + L"\\" + name;
    const auto temp = path + L"-" + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    HANDLE file =
        CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    DWORD count = 0;
    bool ok = WriteFile(file, data, length, &count, nullptr) && count == length && FlushFileBuffers(file);
    CloseHandle(file);
    if (ok)
        ok = MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
    if (!ok)
        DeleteFileW(temp.c_str());
    return ok;
}
} // namespace
bool Storage::saveLanguage(Language language) const {
    return writePreference(dir, L"language.txt", language == Language::Chinese ? "zh" : "en", 2);
}
bool Storage::saveControls(const bind::Layout& layout) const {
    if (!layout.valid())
        return false;
    Bytes b;
    uint32_t schema = 0x314b4253; // SBK1
    b.field(schema);
    for (auto& row : layout.keys)
        for (auto code : row)
            b.bytes[b.at++] = code;
    uint32_t sum = b.checksum();
    b.field(sum);
    return writePreference(dir, L"controls.dat", b.bytes, DWORD(b.at));
}
bool Storage::readControls(bind::Layout& layout) const {
    if (dir.empty())
        return false;
    auto path = dir + L"\\controls.dat";
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    Bytes b;
    DWORD count = 0;
    bool ok = ReadFile(file, b.bytes, sizeof b.bytes, &count, nullptr) != FALSE;
    CloseHandle(file);
    if (!ok || count != 8 + sizeof(layout.keys))
        return false;
    b.reading = true;
    uint32_t tag = 0, stored = 0;
    b.field(tag);
    if (tag != 0x314b4253)
        return false;
    bind::Layout parsed;
    for (auto& row : parsed.keys)
        for (auto& code : row)
            code = b.bytes[b.at++];
    auto sum = b.checksum();
    b.field(stored);
    if (sum != stored || !parsed.valid())
        return false;
    layout = parsed;
    return true;
}
bool Storage::configure(bool portable) {
    if (portable) {
        wchar_t path[32768]{};
        DWORD size = GetModuleFileNameW(nullptr, path, DWORD(std::size(path)));
        if (!size || size >= std::size(path))
            return false;
        dir.assign(path, size);
        auto k = dir.find_last_of(L"\\/");
        if (k == dir.npos)
            return false;
        dir.resize(k);
        dir += L"\\save";
    } else {
        wchar_t home[MAX_PATH]{};
        if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, home)))
            return false;
        dir = home;
        dir += L"\\SunkenBell";
    }
    return true;
}
LoadResult Storage::load(Profile& profile) {
    if (dir.empty())
        return LoadResult::Damaged;
    backupOnly = false;
    if (readSave(dir + Primary, profile))
        return LoadResult::Current;
    backupOnly = true;
    if (readSave(dir + Backup, profile))
        return LoadResult::Backup;
    if (exists(dir + Primary) || exists(dir + Backup))
        return LoadResult::Damaged;
    return LoadResult::Empty;
}
bool Storage::save(const Profile& profile) {
    if (dir.empty() || !validProfile(profile))
        return false;
    if (!CreateDirectoryW(dir.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return false;
    auto primary = dir + Primary, backup = dir + Backup;
    auto temp = dir + L"\\writing-" + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    Bytes b;
    b.pack(profile);
    HANDLE file =
        CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    bool ok = WriteFile(file, b.bytes, DWORD(b.at), &written, nullptr) && written == b.at;
    if (ok)
        ok = FlushFileBuffers(file) != FALSE;
    CloseHandle(file);
    if (ok) {
        if (exists(primary) && !backupOnly) {
            // ReplaceFile preserves the last known good save on the same volume.
            ok = ReplaceFileW(primary.c_str(), temp.c_str(), backup.c_str(), REPLACEFILE_IGNORE_MERGE_ERRORS,
                              nullptr, nullptr) != FALSE;
        } else {
            ok = MoveFileExW(temp.c_str(), primary.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) !=
                 FALSE;
        }
    }
    if (!ok)
        DeleteFileW(temp.c_str());
    else
        backupOnly = false;
    return ok;
}

struct Audio::Device {
    static constexpr int Frames = 384, Count = 4, Queue = 128;
    HWAVEOUT wave = nullptr;
    HANDLE event = nullptr, thread = nullptr;
    WAVEHDR headers[Count]{};
    int16_t buffers[Count][Frames * 2]{};
    Synth synth;
    std::atomic<bool> quit{false}, pause{false}, failed{false};
    std::atomic<int> zone{0}, volume{0}, risk{0};
    std::atomic<unsigned> front{0}, back{0};
    Sound items[Queue]{};
    int prepared = 0;
    bool stopped = false;
    void enqueue(const Sound& s) {
        unsigned w = back.load(std::memory_order_relaxed);
        unsigned next = (w + 1) % Queue;
        if (front.load(std::memory_order_acquire) != next) {
            items[w] = s;
            back.store(next, std::memory_order_release);
        }
    }
    void receive() {
        auto p = front.load(std::memory_order_relaxed);
        while (p != back.load(std::memory_order_acquire)) {
            synth.trigger(items[p]);
            p = (p + 1) % Queue;
        }
        front.store(p, std::memory_order_release);
    }
    bool submit(int i) {
        receive();
        synth.render(buffers[i], Frames, zone.load(), risk.load() * .01f, volume.load(), pause.load());
        return waveOutWrite(wave, &headers[i], sizeof(WAVEHDR)) == MMSYSERR_NOERROR;
    }
    static unsigned __stdcall worker(void* ptr) {
        auto& d = *static_cast<Device*>(ptr);
        int i = 0;
        while (!d.quit.load()) {
            if (WaitForSingleObject(d.event, INFINITE) != WAIT_OBJECT_0)
                break;
            if (d.quit.load())
                break;
            for (int n = 0; n < Count; n++) {
                if (!(d.headers[i].dwFlags & WHDR_DONE))
                    break;
                if (!d.submit(i)) {
                    d.failed.store(true);
                    return 1;
                }
                i = (i + 1) % Count;
            }
        }
        return 0;
    }
    bool open() {
        event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event)
            return false;
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM, 2, Synth::Rate, Synth::Rate * 4, 4, 16, 0};
        if (waveOutOpen(&wave, WAVE_MAPPER, &fmt, reinterpret_cast<DWORD_PTR>(event), 0, CALLBACK_EVENT) !=
            MMSYSERR_NOERROR) {
            wave = nullptr;
            return false;
        }
        for (int i = 0; i < Count; i++) {
            auto& h = headers[i];
            h.lpData = reinterpret_cast<char*>(buffers[i]);
            h.dwBufferLength = sizeof(buffers[i]);
            if (waveOutPrepareHeader(wave, &h, sizeof(h)) != MMSYSERR_NOERROR)
                return false;
            prepared++;
            if (!submit(i))
                return false;
        }
        thread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, worker, this, 0, nullptr));
        return thread != nullptr;
    }
    ~Device() {
        if (thread) {
            quit.store(true);
            SetEvent(event);
            WaitForSingleObject(thread, INFINITE);
            CloseHandle(thread);
        }
        if (wave) {
            waveOutReset(wave);
            for (int i = 0; i < prepared; i++)
                waveOutUnprepareHeader(wave, &headers[i], sizeof(WAVEHDR));
            waveOutClose(wave);
        }
        if (event)
            CloseHandle(event);
    }
};
Audio::Audio() = default;
Audio::~Audio() = default;
bool Audio::start() {
    auto d = std::make_unique<Device>();
    if (!d->open())
        return false;
    device = std::move(d);
    return true;
}
void Audio::stop() {
    device.reset();
}
void Audio::suspend(bool paused) {
    if (!device || device->stopped == paused)
        return;
    if (paused)
        waveOutPause(device->wave);
    else
        waveOutRestart(device->wave);
    device->stopped = paused;
}
void Audio::update(Game& g, bool active) {
    if (device && device->failed.load()) {
        stop();
        g.silent = true;
    }
    if (device) {
        device->zone.store(g.isPlayView() ? int(g.room().zone) : 0);
        device->risk.store(g.mode != Mode::Playing ? 0
                           : g.run().hp == 1       ? 100
                           : g.fighting()          ? 75
                           : g.hunter.time > 0     ? 70
                                                   : 0);
        device->pause.store(g.mode != Mode::Playing && g.mode != Mode::Title && g.mode != Mode::Ending);
        device->volume.store(g.options().volume);
        if (active && g.options().volume)
            for (auto& s : g.sounds)
                device->enqueue(s);
        suspend(!active || !g.options().volume);
    }
    g.sounds.n = 0;
}

uint32_t keyMapping(unsigned vk) {
    switch (vk) {
    case VK_LEFT:
    case 'A':
        return Left;
    case VK_RIGHT:
    case 'D':
        return Right;
    case VK_UP:
    case 'W':
        return Up;
    case VK_DOWN:
    case 'S':
        return Down;
    case VK_SPACE:
    case 'Z':
        return Jump;
    case 'J':
    case 'X':
        return Ring;
    case 'K':
    case VK_SHIFT:
    case VK_LSHIFT:
    case VK_RSHIFT:
        return Dash;
    case VK_RETURN:
    case 'E':
        return Use;
    case 'M':
        return MapKey;
    case VK_TAB:
        return BookKey;
    case VK_ESCAPE:
        return Back;
    case 'R':
        return Retry;
    case VK_F11:
        return Full;
    default:
        return 0;
    }
}
Controller::Controller() {
    for (auto name : {L"xinput1_4.dll", L"xinput9_1_0.dll"}) {
        lib = LoadLibraryExW(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (lib) {
            state = GetProcAddress(lib, "XInputGetState");
            if (state)
                break;
            FreeLibrary(lib);
            lib = nullptr;
        }
    }
}
Controller::~Controller() {
    if (lib)
        FreeLibrary(lib);
}
void Controller::reset() {
    before = 0;
    active = -1;
    scan = 0;
}
bool Controller::poll(Input& in, Game& g) {
    if (!state)
        return false;
    using GetState = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
    GetState query = nullptr;
    static_assert(sizeof(query) == sizeof(state));
    std::memcpy(&query, &state, sizeof(query));
    XINPUT_STATE s{};
    if (active < 0) {
        uint64_t now = GetTickCount64();
        if (now < scan)
            return false;
        scan = now + 1500;
        for (int i = 0; i < 4; i++)
            if (query(i, &s) == ERROR_SUCCESS) {
                active = i;
                break;
            }
        if (active < 0)
            return false;
    } else if (query(active, &s) != ERROR_SUCCESS) {
        reset();
        g.pad = false;
        return false;
    }
    auto& pad = s.Gamepad;
    unsigned raw = pad.wButtons;
    if (pad.bLeftTrigger > 100)
        raw |= 1u << 10;
    if (pad.bRightTrigger > 100)
        raw |= 1u << 11;
    uint32_t stick = 0;
    if (pad.sThumbLX > 14400)
        stick |= Right;
    if (pad.sThumbLX < -14400)
        stick |= Left;
    if (pad.sThumbLY > 17500)
        stick |= Up;
    if (pad.sThumbLY < -17500)
        stick |= Down;
    return process(in, g, raw, stick);
}

bool Controller::process(Input& in, Game& g, unsigned raw, uint32_t stick) {
    const auto physical = raw | (stick << 16);
    const unsigned pressed = physical & ~before;
    before = physical;
    if (pressed)
        g.pad = true;
    if (g.mode == Mode::Bindings && g.editor.waiting) {
        for (int i = 0; i < 16; i++)
            if (pressed & (1u << i)) {
                g.captureButton(i + 1, true);
                break;
            }
        return pressed != 0;
    }
    uint32_t mask = stick, edge = pressed >> 16;
    static constexpr uint32_t menuButtons[] = {Up,    Down,    Left, Right, Back, MapKey, 0,    0,
                                               Retry, BookKey, 0,    Dash,  Jump, Back,   Ring, Dash};
    for (unsigned i = 0; i < 16; i++) {
        if (!(raw & (1u << i)))
            continue;
        unsigned action = menuButtons[i];
        if (g.mode == Mode::Playing) {
            action = g.bindings.lookup(i + 1, true);
            if (i == 11 && !action && g.bindings.lookup(16, true) == Dash)
                action = Dash;
        }
        if (!action && g.closesOverlay(g.bindings.lookup(i + 1, true)))
            action = Back;
        mask |= action;
        if (pressed & (1u << i))
            edge |= action;
    }
    in.held |= mask;
    in.pressed |= edge;
    return pressed != 0;
}
} // namespace tide
