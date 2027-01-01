#pragma once
#include <WinReg/WinReg.hpp>
#include "system.h"

#include <Windows.h>
#include <d2d1_1helper.h>
#include <dwmapi.h>

#pragma comment(lib, "dwmapi.lib")

namespace Direct2D_UI::Win32Utils {
namespace Declaration {
enum AccentState : DWORD {
    ACCENT_DISABLED                   = 0,
    ACCENT_ENABLE_GRADIENT            = 1,
    ACCENT_ENABLE_TRANSPARENTGRADIENT = 2,
    ACCENT_ENABLE_BLURBEHIND          = 3,
    ACCENT_ENABLE_ACRYLICBLURBEHIND   = 4,
    ACCENT_INVALID_STATE              = 5
};

enum WindowCompositionAttribute : DWORD {
    WCA_ACCENT_POLICY = 19
};

struct AccentPolicy {
    AccentState AccentState;
    DWORD       AccentFlags;
    DWORD       GradientColor; // 0xAABBGGRR
    DWORD       AnimationId;
};

struct WindowCompositionAttributeData {
    WindowCompositionAttribute Attrib;
    void*                      pvData;
    SIZE_T                     cbData;
};

using SetWindowCompositionAttributeFn = BOOL(WINAPI*)(HWND, WindowCompositionAttributeData*);
} // namespace Declaration

inline bool IsSystemInDarknessTheme() {
    static winreg::RegKey key{HKEY_CURRENT_USER, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"};

    if (!key) {
        key = winreg::RegKey{HKEY_CURRENT_USER, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"};
        return false;
    }

    return key.GetDwordValue(L"AppsUseLightTheme") == 0;
}

inline DWORD ColorFToAGBR(
    const D2D1::ColorF& color
) {
    const auto channel = [](float value) {
        if (value < 0.f) {
            value = 0.f;
        } else if (value > 1.f) {
            value = 1.f;
        }

        return (DWORD)(value * 255.f + 0.5f);
    };

    return (channel(color.a) << 24) | (channel(color.b) << 16) | (channel(color.g) << 8) | channel(color.r);
}

inline bool SetWindowAcrylic(
    HWND window, const bool& enabled, const D2D1::ColorF& backgroundColor
) {
    if (IsWindows11OrGreater()) {
        const DWM_SYSTEMBACKDROP_TYPE backdrop = enabled ? DWMSBT_TRANSIENTWINDOW : DWMSBT_NONE;
        return SUCCEEDED(DwmSetWindowAttribute(window, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof backdrop));
    }

    static const auto SetWindowCompositionAttribute
        = (Declaration::SetWindowCompositionAttributeFn)(GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetWindowCompositionAttribute"));

    if (SetWindowCompositionAttribute == nullptr) {
        return false;
    }

    Declaration::AccentPolicy accentPolicy{};
    accentPolicy.AccentState   = enabled ? Declaration::ACCENT_ENABLE_ACRYLICBLURBEHIND : Declaration::ACCENT_DISABLED;
    accentPolicy.AccentFlags   = 2;
    accentPolicy.GradientColor = ColorFToAGBR(backgroundColor);
    accentPolicy.AnimationId   = NULL;

    Declaration::WindowCompositionAttributeData data{};
    data.Attrib = Declaration::WCA_ACCENT_POLICY;
    data.pvData = &accentPolicy;
    data.cbData = sizeof accentPolicy;
    return SetWindowCompositionAttribute(window, &data);
}

inline bool SetWindowMica(
    HWND window, const bool& enabled
) {
    if (IsWindows11OrGreater()) {
        const DWM_SYSTEMBACKDROP_TYPE backdrop = enabled ? DWMSBT_MAINWINDOW : DWMSBT_NONE;
        return SUCCEEDED(DwmSetWindowAttribute(window, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof backdrop));
    }

    return false;
}

inline bool SetWindowRounded(
    HWND window, const bool& enabled
) {
    if (IsWindows11OrGreater()) {
        const DWORD corner = enabled ? DWMWCP_ROUND : DWMWCP_DONOTROUND;
        return SUCCEEDED(DwmSetWindowAttribute(window, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner)));
    }

    return false;
}
}; // namespace Direct2D_UI::Win32Utils
