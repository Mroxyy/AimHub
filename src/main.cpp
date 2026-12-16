#include "App.h"
#include "Config.h"

#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <vector>

#ifndef GET_X_LPARAM
#define GET_X_LPARAM(lp) (static_cast<int>(static_cast<short>(LOWORD(lp))))
#define GET_Y_LPARAM(lp) (static_cast<int>(static_cast<short>(HIWORD(lp))))
#endif

namespace {

App* g_app = nullptr;

void handleRawInput(LPARAM lParam) {
    UINT size = 0;
    GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, nullptr,
                    &size, sizeof(RAWINPUTHEADER));
    if (size == 0 || size > 4096) {
        return;
    }
    std::vector<BYTE> buffer(size);
    const UINT copied = GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam),
                                        RID_INPUT, buffer.data(), &size,
                                        sizeof(RAWINPUTHEADER));
    if (copied != size) {
        return;
    }
    const auto* raw = reinterpret_cast<const RAWINPUT*>(buffer.data());
    if (raw->header.dwType == RIM_TYPEMOUSE && g_app) {
        g_app->onMouseDelta(raw->data.mouse.lLastX, raw->data.mouse.lLastY);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam,
                         LPARAM lParam) {
    switch (message) {
        case WM_INPUT:
            handleRawInput(lParam);
            return 0;
        case WM_SIZE:
            if (g_app) {
                g_app->resize(LOWORD(lParam), HIWORD(lParam));
            }
            return 0;
        case WM_MOUSEMOVE:
            if (g_app) {
                g_app->onMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            }
            return 0;
        case WM_LBUTTONDOWN:
            if (g_app) {
                g_app->onLeftDown(GET_X_LPARAM(lParam),
                                  GET_Y_LPARAM(lParam));
            }
            return 0;
        case WM_LBUTTONUP:
            if (g_app) {
                g_app->onLeftUp();
            }
            return 0;
        case WM_KEYDOWN:
            if (g_app) {
                const bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
                const bool alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
                const bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
                g_app->onKeyDown(static_cast<int>(wParam), ctrl, alt, shift);
            }
            return 0;
        case WM_KILLFOCUS:
            if (g_app) {
                g_app->onFocusLost();
            }
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProc(hwnd, message, wParam, lParam);
}

void enableDpiAwareness() {
    using Fn = BOOL(WINAPI*)();
    auto fn = reinterpret_cast<Fn>(
        GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDPIAware"));
    if (fn) {
        fn();
    }
}

bool enableRawInput(HWND hwnd) {
    RAWINPUTDEVICE device{};
    device.usUsagePage = 0x01;  // HID_USAGE_PAGE_GENERIC
    device.usUsage = 0x02;      // HID_USAGE_GENERIC_MOUSE
    device.dwFlags = 0;         // yalnızca pencere odaktayken
    device.hwndTarget = hwnd;
    return RegisterRawInputDevices(&device, 1, sizeof(device)) != FALSE;
}

}  // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    enableDpiAwareness();

    Config config;
    config.load("aimhub.ini");

    const bool fullscreen = config.getBool("fullscreen", false);
    int width = config.getInt("window_width", 1280);
    int height = config.getInt("window_height", 720);
    int posX = 0;
    int posY = 0;
    DWORD style = WS_OVERLAPPEDWINDOW;

    if (fullscreen) {
        MONITORINFO monitorInfo{};
        monitorInfo.cbSize = sizeof(monitorInfo);
        GetMonitorInfo(MonitorFromWindow(nullptr, MONITOR_DEFAULTTOPRIMARY),
                       &monitorInfo);
        width = monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left;
        height = monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top;
        posX = monitorInfo.rcMonitor.left;
        posY = monitorInfo.rcMonitor.top;
        style = WS_POPUP;
    } else {
        width = std::clamp(width, 640, GetSystemMetrics(SM_CXSCREEN));
        height = std::clamp(height, 480, GetSystemMetrics(SM_CYSCREEN));
        posX = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
        posY = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;
    }

    WNDCLASSEXA windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = WndProc;
    windowClass.hInstance = instance;
    windowClass.hIcon = LoadIcon(instance, MAKEINTRESOURCE(1));
    windowClass.hIconSm = windowClass.hIcon;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = "aimhub_window";
    if (!RegisterClassExA(&windowClass)) {
        MessageBoxA(nullptr, "Pencere sinifi kaydedilemedi.", "aimhub", MB_ICONERROR);
        return 1;
    }

    HWND hwnd = CreateWindowExA(0, "aimhub_window", "aimhub - 3D Aim Warmup",
                                style | WS_VISIBLE, posX, posY, width, height,
                                nullptr, nullptr, instance, nullptr);
    if (!hwnd) {
        MessageBoxA(nullptr, "Pencere olusturulamadi.", "aimhub", MB_ICONERROR);
        return 1;
    }

    if (!enableRawInput(hwnd)) {
        MessageBoxA(nullptr, "Raw input baslatilamadi. Fare kontrolu calismayabilir.",
                    "aimhub", MB_ICONWARNING);
    }

    App app(hwnd, width, height);
    g_app = &app;

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    LARGE_INTEGER frequency{};
    LARGE_INTEGER last{};
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&last);

    // Kare siniri: 0 = sinirsiz. Sleep hassasiyeti icin zamanlayici 1 ms.
    const int fpsLimit = config.getInt("fps_limit", 240);
    timeBeginPeriod(1);

    MSG message{};
    bool running = true;
    while (running) {
        while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                running = false;
                break;
            }
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        if (!running) {
            break;
        }

        if (IsIconic(hwnd)) {
            Sleep(50);  // simge durumundayken islemciyi yorma
        }

        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        if (fpsLimit > 0) {
            const LONGLONG frameTicks = frequency.QuadPart / fpsLimit;
            while (now.QuadPart - last.QuadPart < frameTicks) {
                const LONGLONG left = frameTicks - (now.QuadPart - last.QuadPart);
                Sleep(left * 1000 / frequency.QuadPart >= 2 ? 1 : 0);
                QueryPerformanceCounter(&now);
            }
        }
        float dt = static_cast<float>(now.QuadPart - last.QuadPart) /
                   static_cast<float>(frequency.QuadPart);
        last = now;
        dt = std::min(dt, 0.05f);

        app.update(dt);
        app.draw();

        if (app.wantsExit()) {
            PostMessageA(hwnd, WM_CLOSE, 0, 0);
        }
    }

    timeEndPeriod(1);
    g_app = nullptr;
    app.save();
    return 0;
}
