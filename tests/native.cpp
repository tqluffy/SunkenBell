#include "platform.hpp"
#include <psapi.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <cstdio>
#include <vector>
#include <string>

namespace fs = std::filesystem;
using namespace tide;
namespace {
void require(bool ok, const char* reason) {
    if (!ok)
        throw std::runtime_error(reason);
}
struct Sandbox {
    fs::path root;
    Storage files;
    Sandbox() {
        root = fs::absolute(L".wincheck-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                            std::to_wstring(GetTickCount64()));
        require(fs::create_directory(root), "Cannot create test folder");
        files.dir = (root / L"save").wstring();
    }
    ~Sandbox() {
        std::error_code ec;
        for (auto file : {L"profile.sav", L"profile.bak"})
            fs::remove(root / L"save" / file, ec);
        fs::remove(root / L"save", ec);
        fs::remove(root / L"SunkenBell.exe", ec);
        fs::remove(root, ec);
    }
};
struct Process {
    PROCESS_INFORMATION pi{};
    HWND hwnd = nullptr;
    ~Process() {
        if (pi.hProcess) {
            if (WaitForSingleObject(pi.hProcess, 0) != WAIT_OBJECT_0) {
                if (hwnd)
                    PostMessageW(hwnd, WM_CLOSE, 0, 0);
                if (WaitForSingleObject(pi.hProcess, 3500) == WAIT_TIMEOUT) {
                    TerminateProcess(pi.hProcess, 3);
                    WaitForSingleObject(pi.hProcess, 2500);
                }
            }
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        }
    }
    void open(const fs::path& path) {
        std::wstring command = L"\"" + path.wstring() + L"\" --windowed --portable --mute";
        STARTUPINFOW info{};
        info.cb = sizeof(info);
        info.dwFlags = STARTF_USESHOWWINDOW;
        info.wShowWindow = SW_HIDE;
        require(CreateProcessW(path.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                               path.parent_path().c_str(), &info, &pi) != 0,
                "Launch failed");
        WaitForInputIdle(pi.hProcess, 5000);
        for (int attempt = 0; attempt < 80 && !hwnd; attempt++) {
            HWND w = nullptr;
            while ((w = FindWindowExW(nullptr, w, L"SunkenBell.Wuting.Native", nullptr)) != nullptr) {
                DWORD pid = 0;
                GetWindowThreadProcessId(w, &pid);
                if (pid == pi.dwProcessId) {
                    hwnd = w;
                    break;
                }
            }
            if (!hwnd)
                Sleep(50);
        }
        require(hwnd != nullptr, "No game window created");
        require(!IsWindowVisible(hwnd), "Test window should stay hidden");
        Sleep(160);
    }
    void key(int key, bool held) {
        require(PostMessageW(hwnd, held ? WM_KEYDOWN : WM_KEYUP, key, held ? 1 : LPARAM(0xc0000001)) != 0,
                "Key dispatch failed");
    }
    void tap(int vk, int wait = 95) {
        key(vk, true);
        key(vk, false);
        Sleep(wait);
    }
    void report() {
        PROCESS_MEMORY_COUNTERS_EX counters{};
        GetProcessMemoryInfo(pi.hProcess, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof counters);
        std::printf("Hidden game working set %.2f MiB, private commit %.2f MiB, GDI handles %lu.\n",
                    counters.WorkingSetSize / 1048576., counters.PrivateUsage / 1048576.,
                    GetGuiResources(pi.hProcess, GR_GDIOBJECTS));
    }
    void close() {
        require(PostMessageW(hwnd, WM_CLOSE, 0, 0) != 0, "WM_CLOSE failed");
        require(WaitForSingleObject(pi.hProcess, 5000) == WAIT_OBJECT_0, "Exit timed out");
        DWORD code = 1;
        GetExitCodeProcess(pi.hProcess, &code);
        require(code == 0, "Game exit was not clean");
    }
};
} // namespace
void nativeFiles() {
    Sandbox box;
    auto& s = box.files;
    Profile p, loaded;
    require(s.load(p) == LoadResult::Empty, "Fresh save folder should be empty");
    Game g;
    g.init({}, 210911, 3021);
    g.start(0, 0);
    g.run().flags = Tools;
    g.run().ticks = 0x100000048ull;
    g.run().rings = 85;
    g.start(1, 123456);
    g.enter(28, 349, Ground);
    g.data.opts.clock = 1;
    g.data.records[1][2] = 0x200000537ull;
    g.data.bestSeeds[2] = 123456;
    g.data.endings = 4;
    p = g.data;
    require(s.save(p), "Failed to write first save");
    require(s.load(loaded) == LoadResult::Current, "First save unreadable");
    require(loaded.runs[0].ticks == p.runs[0].ticks && loaded.records[1][2] == p.records[1][2] &&
                loaded.runs[1].seed == 123456 && loaded.bestSeeds[2] == 123456 &&
                loaded.runs[1].phones == p.runs[1].phones && loaded.opts.clock && loaded.last == 1,
            "Fields lost on save roundtrip");
    p.runs[0].rings = 86;
    require(s.save(p), "Second write failed");
    p.runs[0].rings = 87;
    require(s.save(p), "Rotating the backup failed");
    fs::path current = fs::path(s.dir) / L"profile.sav";
    auto size = fs::file_size(current);
    require(size > 200 && size < 512, "Unexpected size");
    {
        std::fstream f(current, std::ios::in | std::ios::out | std::ios::binary);
        f.seekp(23);
        f.put(char(118));
    }
    require(s.load(loaded) == LoadResult::Backup && loaded.runs[0].rings == 86,
            "Could not recover after corruption");
    require(s.save(loaded), "Could not rewrite damaged save");
    fs::resize_file(current, 11);
    require(s.load(loaded) == LoadResult::Backup && loaded.runs[0].rings == 86, "Backup lost during recovery");
    fs::resize_file(fs::path(s.dir) / L"profile.bak", 0);
    require(s.load(loaded) == LoadResult::Damaged, "Invalid backup accepted");
    require(s.save(loaded) && s.load(loaded) == LoadResult::Current, "Could not restart after file loss");
    p.runs[1].room = 100;
    require(!s.save(p), "Invalid profile accepted");
    require(keyMapping(VK_SPACE) == Jump && keyMapping('X') == Ring && keyMapping('K') == Dash &&
                keyMapping(VK_RETURN) == Use && keyMapping(VK_F11) == Full && keyMapping(0) == 0,
            "Key mapping invalid");
    std::printf(
        "Portable save schema (%llu bytes): two slots, 64-bit fields, rotation, corruption and recovery OK.\n",
        static_cast<unsigned long long>(size));
}
void windowSmoke(const fs::path& exe) {
    Sandbox box;
    auto game = box.root / L"SunkenBell.exe";
    fs::copy_file(exe, game);
    Profile a{}, b{};
    {
        Process p;
        p.open(game);
        // Open the about card via real WM_LBUTTONDOWN, then use the keyboard.
        // No copy is requested, so an existing clipboard stays untouched.
        RECT rc{};
        GetClientRect(p.hwnd, &rc);
        int x = 110 * rc.right / W, y = 208 * rc.bottom / H;
        PostMessageW(p.hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
        PostMessageW(p.hwnd, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
        Sleep(121);
        p.tap(VK_ESCAPE);
        p.tap(VK_DOWN);
        p.tap(VK_DOWN);
        p.tap(VK_RETURN, 356);
        require(box.files.load(a) == LoadResult::Current && a.runs[0].active,
                "Enter did not start story or save to portable path");
        p.tap(VK_ESCAPE, 145); // dismiss prologue
        p.key('D', true);
        Sleep(564);
        p.key(VK_SPACE, true);
        Sleep(837);
        p.key(VK_SPACE, false);
        Sleep(210);
        p.key(VK_SPACE, true);
        Sleep(767);
        p.key(VK_SPACE, false);
        Sleep(1107);
        p.key('D', false);
        Sleep(94);
        p.tap('J');
        p.tap('M');
        p.tap(VK_TAB);
        p.tap(VK_ESCAPE);
        p.tap(VK_F11, 210);
        require((GetWindowLongPtrW(p.hwnd, GWL_STYLE) & WS_POPUP) != 0, "Borderless style not set");
        p.tap(VK_F11, 200);
        require((GetWindowLongPtrW(p.hwnd, GWL_STYLE) & WS_CAPTION) != 0, "Window caption not restored");
        p.report();
        p.close();
    }
    require(box.files.load(a) == LoadResult::Current, "Game did not save at shutdown");
    std::printf("Native key input -> room %d, %u rings, %llu ticks.\n", a.runs[0].room, a.runs[0].rings,
                static_cast<unsigned long long>(a.runs[0].ticks));
    require(a.runs[0].ticks > 200 && a.runs[0].rings > 0, "Movement and ring input missing");
    require(!a.opts.fullscreen, "F11 roundtrip failed");
    {
        Process p;
        p.open(game);
        p.tap(VK_RETURN, 480);
        p.tap('J');
        p.tap(VK_ESCAPE);
        p.close();
    }
    require(box.files.load(b) == LoadResult::Current && b.runs[0].ticks > a.runs[0].ticks &&
                b.runs[0].rings > a.runs[0].rings && b.runs[0].room == a.runs[0].room,
            "Continue failed to restore checkpoint");
    std::puts("Hidden Win32 launch, author menu, game input, map, journal, fullscreen, portable write, resume and "
              "shutdown OK.");
}
void audioSmoke() {
    Audio audio;
    Game g;
    g.init({}, 122111, 59);
    g.data.opts.volume = 0;
    require(audio.start(), "No waveOut device available");
    Sleep(280);
    audio.update(g, false);
    Sleep(80);
    audio.suspend(false);
    Sleep(75);
    audio.update(g, true);
    require(!g.silent, "waveOut buffer delivery failed");
    audio.stop();
    std::puts("waveOut opened, submitted silent PCM, suspended, resumed and shut down.");
}
