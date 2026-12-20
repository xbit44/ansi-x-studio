#pragma once
#include <windows.h>
#include <algorithm>
#include <sstream>
#include <string>

namespace studio_window {
// Store the normal window relative to its display's work area. An absolute
// desktop position can point at a different screen after rearranging displays.
struct Position {
    std::wstring device;
    LONG x{}, y{}, width{}, height{};
    bool maximized{};
};

inline void save(HWND window, const wchar_t* ini, const WINDOWPLACEMENT* beforeFull) {
    WINDOWPLACEMENT normal{sizeof(WINDOWPLACEMENT)};
    if (beforeFull) normal = *beforeFull;
    else if (!GetWindowPlacement(window, &normal)) return;
    bool minimized = normal.showCmd == SW_SHOWMINIMIZED;
    bool maximized = normal.showCmd == SW_SHOWMAXIMIZED ||
                     (minimized && (normal.flags & WPF_RESTORETOMAXIMIZED));
    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &info)) return;
    // WINDOWPLACEMENT uses workspace coordinates for a standard top-level
    // window. GetWindowRect uses screen coordinates. Avoid taskbar drift.
    RECT r = normal.rcNormalPosition;
    if (!beforeFull && !minimized && !maximized) {
        if (!GetWindowRect(window, &r)) return;
        OffsetRect(&r, -info.rcWork.left, -info.rcWork.top);
    } else {
        OffsetRect(&r, -info.rcMonitor.left, -info.rcMonitor.top);
    }
    if (r.right <= r.left || r.bottom <= r.top) return;
    std::wostringstream data;
    data << info.szDevice << L' ' << r.left << L' ' << r.top << L' '
         << r.right - r.left << L' ' << r.bottom - r.top << L' ' << maximized;
    WritePrivateProfileStringW(L"Studio", L"Window", data.str().c_str(), ini);
}

inline bool fit(Position& p, const MONITORINFOEXW& info) {
    if (p.device != info.szDevice) return false;
    const RECT& a = info.rcWork;
    if (a.right <= a.left || a.bottom <= a.top) return false;
    p.width = std::min(p.width, a.right - a.left);
    p.height = std::min(p.height, a.bottom - a.top);
    p.x = a.left + std::clamp(p.x, 0L, a.right - a.left - p.width);
    p.y = a.top + std::clamp(p.y, 0L, a.bottom - a.top - p.height);
    return true;
}

inline BOOL CALLBACK match(HMONITOR monitor, HDC, LPRECT, LPARAM param) {
    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    auto& p = *reinterpret_cast<Position*>(param);
    if (!GetMonitorInfoW(monitor, &info) || !fit(p, info)) return TRUE;
    p.device.clear();
    return FALSE;
}

inline bool restore(const wchar_t* ini, Position& result) {
    wchar_t data[160]{};
    GetPrivateProfileStringW(L"Studio", L"Window", L"", data, 160, ini);
    std::wistringstream stream(data);
    Position p;
    if (!(stream >> p.device >> p.x >> p.y >> p.width >> p.height >> p.maximized) ||
        !(stream >> std::ws).eof() || p.width < 730 || p.height < 560) return false;
    EnumDisplayMonitors(nullptr, nullptr, match, reinterpret_cast<LPARAM>(&p));
    if (!p.device.empty()) return false;
    result = p;
    return true;
}
} // namespace studio_window
