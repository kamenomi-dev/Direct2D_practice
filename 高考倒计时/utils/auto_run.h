#pragma once
#include <WinReg/RegKey.hpp>

#include <Windows.h>

_Success_(return == true)
extern inline bool SetAutoRunAsCurrentUser(
    const std::wstring& programName, const bool& enabled
) {
    std::wstring path(MAX_PATH, L'\0');
    const auto actualLength = GetModuleFileNameW(nullptr, path.data(), (DWORD)path.size());

    if (actualLength == 0 || actualLength >= path.size()) {
        return false;
    }
    path.resize(actualLength);

    winreg::RegKey key{HKEY_CURRENT_USER, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run"};
    if (!key) {
        return false;
    }

    if (enabled) {
        const auto testPath = key.TryGetStringValue(programName);
        if (testPath && *testPath == path) {
            return true;
        }
        return key.TrySetStringValue(programName, path).IsOk();
    }

    const auto result = key.TryDeleteValue(programName);
    return result.IsOk() || result.Code() == ERROR_FILE_NOT_FOUND;
}
