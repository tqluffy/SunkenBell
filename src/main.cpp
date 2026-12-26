#include "paint.hpp"
#include "platform.hpp"
#include <shellapi.h>
#include <algorithm>
#include <memory>
#include <string>
#include <cstdint>
#include <cstring>

namespace tide {
namespace {
constexpr Text WindowName{L"沉铃   /   SUNKEN BELL", L"Sunken Bell"};
const wchar_t WindowClass[] = L"SunkenBell.Wuting.Native";
const wchar_t EnglishUsage[] =
    L"Sunken Bell     Windows x64\r\n\r\n"
    L"An offline horror platform adventure. Run without options to play.\r\n"
    L"SunkenBell.exe [--portable] [--windowed] [--mute] [-h | --help]\r\n\r\n"
    L"  --portable    Save progress and language in save beside the executable\r\n"
    L"  --windowed    Start in a window even if fullscreen was saved\r\n"
    L"  --mute        Skip audio for this session\r\n"
    L"  -h, --help    Show help and exit\r\n\r\n"
    L"Example   SunkenBell.exe --portable --windowed\r\n"
    L"Arrows or WASD to select, Enter to confirm. Esc pauses. F11 toggles fullscreen.\r\n"
    L"Change the language in Settings on the title or pause menu.\r\n"
    L"Exit codes   0 normal or help, 1 startup failure, 2 invalid option.";
const wchar_t ChineseUsage[] = L"沉铃  Sunken Bell     Windows x64\r\n\r\n"
                               L"一款离线恐怖探索平台游戏。双击运行，或使用下列启动选项。\r\n"
                               L"SunkenBell.exe [--portable] [--windowed] [--mute] [-h | --help]\r\n\r\n"
                               L"  --portable    将存档放在程序旁的 save 文件夹\r\n"
                               L"  --windowed    以窗口模式启动，忽略已保存的全屏设置\r\n"
                               L"  --mute        本次启动不打开音频设备\r\n"
                               L"  -h, --help    显示帮助并退出\r\n\r\n"
                               L"示例   SunkenBell.exe --portable --windowed\r\n"
                               L"方向键或 WASD 选择，回车确定。Esc 暂停，F11 切换全屏。\r\n"
                               L"主菜单或暂停菜单的游戏设置中可以切换语言。\r\n"
                               L"正常退出或查看帮助返回 0，初始化失败返回 1，参数错误返回 2。";
struct Launch {
    bool portable = false, mute = false, windowed = false, help = false, error = false;
    Launch() {
        int count = 0;
        auto args = CommandLineToArgvW(GetCommandLineW(), &count);
        if (!args)
            return;
        for (int i = 1; i < count; i++) {
            if (!std::wcscmp(args[i], L"--portable"))
                portable = true;
            else if (!std::wcscmp(args[i], L"--mute"))
                mute = true;
            else if (!std::wcscmp(args[i], L"--windowed"))
                windowed = true;
            else if (!std::wcscmp(args[i], L"-h") || !std::wcscmp(args[i], L"--help") ||
                     !std::wcscmp(args[i], L"/?"))
                help = true;
            else
                error = true;
        }
        LocalFree(args);
    }
};
void help(bool error, bool portable) {
    Storage settings;
    Language language;
    if (!settings.configure(portable) || !settings.readLanguage(language))
        language = languageForWindowsUI(GetUserDefaultUILanguage());
    const wchar_t* Usage = language == Language::English ? EnglishUsage : ChineseUsage;
    DWORD written = 0;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!out || out == INVALID_HANDLE_VALUE || GetFileType(out) == FILE_TYPE_UNKNOWN) {
        if (AttachConsole(ATTACH_PARENT_PROCESS))
            out = GetStdHandle(STD_OUTPUT_HANDLE);
    }
    DWORD mode = 0;
    if (out && out != INVALID_HANDLE_VALUE && GetConsoleMode(out, &mode)) {
        WriteConsoleW(out, Usage, DWORD(std::wcslen(Usage)), &written, nullptr);
        WriteConsoleW(out, L"\r\n", 2, &written, nullptr);
    } else if (out && out != INVALID_HANDLE_VALUE && GetFileType(out) != FILE_TYPE_UNKNOWN) {
        char bytes[2048];
        int n = WideCharToMultiByte(CP_UTF8, 0, Usage, -1, bytes, int(sizeof bytes), nullptr, nullptr);
        if (n > 0)
            WriteFile(out, bytes, DWORD(n - 1), &written, nullptr);
    } else
        MessageBoxW(nullptr, Usage, WindowName.in(language),
                    MB_OK | (error ? MB_ICONWARNING : MB_ICONINFORMATION));
}
bool copyText(HWND window, const wchar_t* value) {
    const SIZE_T bytes = (std::wcslen(value) + 1) * sizeof(wchar_t);
    HGLOBAL text = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!text)
        return false;
    void* ptr = GlobalLock(text);
    if (!ptr) {
        GlobalFree(text);
        return false;
    }
    std::memcpy(ptr, value, bytes);
    GlobalUnlock(text);
    if (!OpenClipboard(window)) {
        GlobalFree(text);
        return false;
    }
    bool ok = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, text) != nullptr;
    CloseClipboard();
    if (!ok)
        GlobalFree(text);
    return ok;
}
int64_t counter() {
    LARGE_INTEGER n;
    QueryPerformanceCounter(&n);
    return n.QuadPart;
}

struct Window {
    Game game{};
    Renderer renderer{};
    Audio audio{};
    Storage files{};
    Language displayedLanguage = Language::Chinese;
    Controller controller{};
    HWND hwnd = nullptr;
    BITMAPINFO bmi{};
    WINDOWPLACEMENT saved{sizeof(WINDOWPLACEMENT)};
    RECT viewport{};
    bool active = true, minimized = false, fullscreen = false, hidden = false, painted = false,
         restartClock = false;
    bool held[256]{};
    uint32_t keys = 0, taps = 0;
    bool recovery = false, allowWrite = true;
    int64_t frequency = 0;
    uint64_t nextSave = 0;
    int lastRoom = -1;
    int pointerX = -1, pointerY = -1;

    void autosave(bool force = false) {
        if (!allowWrite || !(force || game.dirty))
            return;
        auto now = GetTickCount64();
        if (!force && now < nextSave && lastRoom == game.run().room)
            return;
        game.saveFailed = !files.save(game.data);
        if (!game.saveFailed) {
            game.dirty = false;
            lastRoom = game.run().room;
            nextSave = now + 300;
        } else
            nextSave = now + 4500;
    }
    void bounds() {
        RECT r{};
        GetClientRect(hwnd, &r);
        int w = r.right, h = r.bottom;
        if (!w || !h)
            return;
        int vw = w, vh = w * H / W;
        if (vh > h) {
            vh = h;
            vw = h * W / H;
        }
        viewport = {(w - vw) / 2, (h - vh) / 2, (w + vw) / 2, (h + vh) / 2};
        InvalidateRect(hwnd, nullptr, FALSE);
    }
    void present(HDC dc, bool repaint) {
        if (repaint) {
            RECT r{};
            GetClientRect(hwnd, &r);
            if (viewport.left || viewport.top) {
                int old = SaveDC(dc);
                ExcludeClipRect(dc, viewport.left, viewport.top, viewport.right, viewport.bottom);
                FillRect(dc, &r, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
                RestoreDC(dc, old);
            }
        }
        if (!painted)
            return;
        SetStretchBltMode(dc, COLORONCOLOR);
        StretchDIBits(dc, viewport.left, viewport.top, viewport.right - viewport.left,
                      viewport.bottom - viewport.top, 0, 0, W, H, renderer.image.pix.data(), &bmi, DIB_RGB_COLORS,
                      SRCCOPY);
    }
    void toggle(bool full) {
        if (fullscreen == full)
            return;
        fullscreen = full;
        if (full) {
            GetWindowPlacement(hwnd, &saved);
            MONITORINFO monitor{sizeof(MONITORINFO)};
            GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor);
            auto b = monitor.rcMonitor;
            SetWindowLongPtrW(hwnd, GWL_STYLE, WS_POPUP | (hidden ? 0 : WS_VISIBLE));
            SetWindowPos(hwnd, HWND_TOP, b.left, b.top, b.right - b.left, b.bottom - b.top,
                         SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_NOACTIVATE);
        } else {
            SetWindowLongPtrW(hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | (hidden ? 0 : WS_VISIBLE));
            SetWindowPlacement(hwnd, &saved);
            SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_NOACTIVATE);
        }
        bounds();
        restartClock = true;
    }
    void key(unsigned vk, bool pressed) {
        if (vk >= 256)
            return;
        if (pressed && !held[vk]) {
            uint32_t flag = keyMapping(vk);
            taps |= flag;
            if (flag)
                game.pad = false;
        }
        held[vk] = pressed;
        keys = 0;
        for (unsigned i = 0; i < 256; i++)
            if (held[i])
                keys |= keyMapping(i);
    }
    void focus(bool awake) {
        if (active == awake)
            return;
        active = awake;
        restartClock = true;
        if (!active) {
            std::fill(std::begin(held), std::end(held), false);
            keys = taps = 0;
            controller.reset();
            if (game.mode == Mode::Playing)
                game.setMode(Mode::Pause);
            if (game.run().active)
                autosave(true);
            audio.suspend(true);
        }
    }
    LRESULT handle(UINT msg, WPARAM w, LPARAM l) {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            HDC dc = BeginPaint(hwnd, &paint);
            present(dc, true);
            EndPaint(hwnd, &paint);
            return 0;
        }
        case WM_SETFOCUS:
            focus(true);
            return 0;
        case WM_KILLFOCUS:
            focus(false);
            return 0;
        case WM_SIZE:
            minimized = w == SIZE_MINIMIZED;
            if (minimized)
                focus(false);
            else
                bounds();
            return 0;
        case WM_ENTERSIZEMOVE:
            focus(false);
            return 0;
        case WM_EXITSIZEMOVE:
            focus(GetFocus() == hwnd);
            bounds();
            return 0;
        case WM_DPICHANGED:
            if (!fullscreen) {
                RECT& b = *reinterpret_cast<RECT*>(l);
                SetWindowPos(hwnd, nullptr, b.left, b.top, b.right - b.left, b.bottom - b.top,
                             SWP_NOZORDER | SWP_NOACTIVATE);
            }
            return 0;
        case WM_GETMINMAXINFO: {
            auto& limits = *reinterpret_cast<MINMAXINFO*>(l);
            limits.ptMinTrackSize = {W + 18, H + 40};
            return 0;
        }
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN: {
            int w0 = viewport.right - viewport.left, h0 = viewport.bottom - viewport.top;
            if (!w0 || !h0 || !active)
                return 0;
            int x = (int(short(LOWORD(l))) - viewport.left) * W / w0;
            int y = (int(short(HIWORD(l))) - viewport.top) * H / h0;
            bool clicked = msg == WM_LBUTTONDOWN;
            if (clicked || x != pointerX || y != pointerY) {
                taps |= game.pointer(x, y, clicked);
                pointerX = x;
                pointerY = y;
            }
            return 0;
        }
        case WM_RBUTTONDOWN:
            if (active) {
                taps |= game.mode == Mode::Playing ? Ring : Back;
                game.pad = false;
            }
            return 0;
        case WM_MOUSEWHEEL:
            if (game.mode != Mode::Playing && active) {
                taps |= GET_WHEEL_DELTA_WPARAM(w) > 0 ? Up : Down;
                game.pad = false;
            }
            return 0;
        case WM_KEYDOWN:
        case WM_KEYUP:
            key(unsigned(w), msg == WM_KEYDOWN);
            return 0;
        case WM_SYSKEYDOWN:
            if (w == VK_RETURN) {
                if (!(l & (LPARAM(1) << 30)))
                    taps |= Full;
                return 0;
            }
            break;
        case WM_SYSKEYUP:
            if (w == VK_RETURN) {
                key(unsigned(w), false);
                return 0;
            }
            break;
        case WM_SETCURSOR:
            if (LOWORD(l) == HTCLIENT && fullscreen && game.mode == Mode::Playing) {
                SetCursor(nullptr);
                return TRUE;
            }
            break;
        case WM_QUERYENDSESSION:
            autosave(game.run().active != 0);
            return TRUE;
        case WM_CLOSE:
            game.quitting = true;
            return 0;
        case WM_DESTROY:
            game.quitting = true;
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(hwnd, msg, w, l);
    }
    static LRESULT CALLBACK procedure(HWND wnd, UINT msg, WPARAM w, LPARAM l) {
        auto self = reinterpret_cast<Window*>(GetWindowLongPtrW(wnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            self = static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            self->hwnd = wnd;
            SetWindowLongPtrW(wnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        if (!self)
            return DefWindowProcW(wnd, msg, w, l);
        return self->handle(msg, w, l);
    }
    bool start(HINSTANCE app, int show, const Launch& launch) {
        hidden = show == SW_HIDE;
        LARGE_INTEGER freq;
        QueryPerformanceFrequency(&freq);
        frequency = freq.QuadPart;
        WNDCLASSEXW cls{};
        cls.cbSize = sizeof cls;
        cls.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
        cls.hInstance = app;
        cls.lpfnWndProc = procedure;
        cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        cls.lpszClassName = WindowClass;
        cls.hIcon = LoadIconW(app, MAKEINTRESOURCEW(101));
        cls.hIconSm = cls.hIcon;
        if (!RegisterClassExW(&cls))
            return false;
        Profile profile{};
        bool configured = files.configure(launch.portable);
        auto found = configured ? files.load(profile) : LoadResult::Damaged;
        // Consult the user's Windows display language only on a first run
        // (or if the preference file is unavailable or invalid).
        bool knownLanguage = configured && files.readLanguage(displayedLanguage);
        if (!knownLanguage)
            displayedLanguage = languageForWindowsUI(GetUserDefaultUILanguage());
        game.language = displayedLanguage;
        recovery = found == LoadResult::Backup;
        allowWrite = configured;
        if (launch.windowed)
            profile.opts.fullscreen = 0;
        SYSTEMTIME now;
        GetLocalTime(&now);
        game.init(profile, (now.wYear % 100) * 10000 + now.wMonth * 100 + now.wDay,
                  uint32_t(counter()) ^ GetCurrentProcessId());
        if (found == LoadResult::Damaged)
            game.saveFailed = true;
        if (recovery)
            game.mark();
        auto& h = bmi.bmiHeader;
        h.biSize = sizeof(h);
        h.biWidth = W;
        h.biHeight = -H;
        h.biPlanes = 1;
        h.biBitCount = 32;
        h.biCompression = BI_RGB;

        RECT desktop{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &desktop, 0);
        int sw = desktop.right - desktop.left, sh = desktop.bottom - desktop.top;
        int scale = clampi(std::min(int(sw * .84f / W), int(sh * .84f / H)), 1, 6);
        if (scale == 1 && sw >= 1000 && sh >= 600)
            scale = 2;
        RECT rc{0, 0, W * scale, H * scale};
        AdjustWindowRectEx(&rc, WS_OVERLAPPEDWINDOW, FALSE, 0);
        int width = rc.right - rc.left, height = rc.bottom - rc.top;
        if (!CreateWindowExW(0, WindowClass, game.tr(WindowName), WS_OVERLAPPEDWINDOW,
                             desktop.left + (sw - width) / 2, desktop.top + (sh - height) / 2, width, height,
                             nullptr, nullptr, app, this))
            return false;
        if (!knownLanguage)
            game.languageSaveFailed = !files.saveLanguage(game.language);
        game.silent = launch.mute || !audio.start();
        bounds();
        renderer.draw(game);
        painted = true;
        ShowWindow(hwnd, hidden ? SW_HIDE : show == SW_SHOWMAXIMIZED ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL);
        if (game.options().fullscreen)
            toggle(true);
        UpdateWindow(hwnd);
        if (hidden)
            active = true;
        return true;
    }
    void frame(double& accumulator) {
        Input in{keys, taps};
        if (!hidden)
            controller.poll(in, game);
        if (accumulator >= Step) {
            taps = 0;
            for (int i = 0; accumulator >= Step && i < 12; i++) {
                game.tick(in);
                in.pressed = 0;
                accumulator -= Step;
                if (game.quitting)
                    break;
            }
        } else
            taps = in.pressed;
        if (game.quitting)
            return;
        if (displayedLanguage != game.language) {
            displayedLanguage = game.language;
            SetWindowTextW(hwnd, game.tr(WindowName));
            game.languageSaveFailed = !files.saveLanguage(game.language);
        }
        if (game.mode == Mode::About && game.copyRequest >= 0 && game.copyRequest < 2) {
            game.copyStatus = copyText(hwnd, Contacts[game.copyRequest]) ? 1 : -1;
            game.copyRequest = -1;
        }
        if (fullscreen != bool(game.options().fullscreen))
            toggle(!fullscreen);
        audio.update(game, active);
        if (fullscreen && game.mode != Mode::Playing)
            SetCursor(LoadCursorW(nullptr, IDC_ARROW));
        renderer.draw(game);
        if (recovery && game.mode == Mode::Title) {
            auto& c = renderer.image;
            c.text(240, 7, game.tr(L"已从备用存档恢复", L"Restored from backup"), Gold, 12, Align::Center);
        }
        if (game.silent && game.mode == Mode::Options && !game.languageSaveFailed && !game.saveFailed)
            renderer.image.text(240, 0, game.tr(L"音频设备未启用", L"Audio disabled"), Gold, 12, Align::Center);
        painted = true;
        HDC dc = GetDC(hwnd);
        present(dc, false);
        ReleaseDC(hwnd, dc);
        autosave();
    }
    int loop() {
        // No busy waiting. Messages wake the loop immediately, and an absolute
        // frame schedule prevents long-term drift in either refresh mode.
        HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 0x00000002, TIMER_ALL_ACCESS);
        if (!timer)
            timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
        int64_t last = counter(), target = last;
        double accumulator = Step;
        while (!game.quitting) {
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) {
                    game.quitting = true;
                    break;
                }
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            if (game.quitting)
                break;
            if (!active || minimized) {
                if (!minimized && painted) {
                    renderer.draw(game);
                    HDC dc = GetDC(hwnd);
                    present(dc, false);
                    ReleaseDC(hwnd, dc);
                }
                MsgWaitForMultipleObjectsEx(0, nullptr, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
                restartClock = true;
                continue;
            }
            int64_t now = counter();
            if (restartClock) {
                restartClock = false;
                last = target = now;
                accumulator = Step;
            }
            if (now < target) {
                int64_t delta = target - now;
                LARGE_INTEGER due;
                due.QuadPart = -std::max<int64_t>(1, delta * 10000000 / frequency);
                if (timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE))
                    MsgWaitForMultipleObjectsEx(1, &timer, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
                else
                    MsgWaitForMultipleObjectsEx(0, nullptr, DWORD(std::max<int64_t>(1, delta * 1000 / frequency)),
                                                QS_ALLINPUT, MWMO_INPUTAVAILABLE);
                continue;
            }
            accumulator = std::min(.1, accumulator + double(now - last) / frequency);
            last = now;
            frame(accumulator);
            int hz = game.options().fps120 ? 120 : 60;
            if (game.mode != Mode::Playing && game.mode != Mode::Title && game.mode != Mode::Ending &&
                game.mode != Mode::Dying)
                hz = 60;
            int64_t interval = frequency / hz;
            target += interval;
            if (target < now - interval)
                target = now + interval;
        }
        if (timer)
            CloseHandle(timer);
        audio.stop();
        if (game.run().active || game.dirty)
            autosave(true);
        if (IsWindow(hwnd))
            DestroyWindow(hwnd);
        return 0;
    }
};
} // namespace
} // namespace tide

int WINAPI wWinMain(HINSTANCE app, HINSTANCE, PWSTR, int show) {
    using namespace tide;
    Launch launch;
    if (launch.error || launch.help) {
        help(launch.error, launch.portable);
        return launch.error ? 2 : 0;
    }
    auto state = std::make_unique<Window>();
    if (!state->start(app, show, launch)) {
        if (show != SW_HIDE)
            MessageBoxW(nullptr,
                        state->game.tr(L"无法创建游戏窗口。请检查桌面和显示设备。",
                                       L"Could not create the game window. Check your display settings."),
                        state->game.tr(WindowName), MB_OK | MB_ICONERROR);
        return 1;
    }
    return state->loop();
}
