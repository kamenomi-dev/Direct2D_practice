#pragma once
#include <WinReg/WinReg.hpp>

namespace Direct2D_UI::Win32Utils {
inline bool IsSystemInDarknessTheme() {
    static winreg::RegKey key{HKEY_CURRENT_USER, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"};

    if (!key) {
        key = winreg::RegKey{HKEY_CURRENT_USER, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"};
        return false;
    }

    return key.GetDwordValue(L"AppsUseLightTheme") == 0;
}
} // namespace Direct2D_UI::Win32Utils