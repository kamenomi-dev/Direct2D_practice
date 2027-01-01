#pragma once
#include <Windows.h>
#include <WinReg/WinReg.hpp>

#pragma comment(lib, "ntdll.lib")

extern "C" {
NTSYSAPI
VOID NTAPI RtlGetNtVersionNumbers(_Out_opt_ PULONG NtMajorVersion, _Out_opt_ PULONG NtMinorVersion, _Out_opt_ PULONG NtBuildNumber);
}

namespace Direct2D_UI::Win32Utils {
bool IsWindows11OrGreater() {
    unsigned long majorVersion;
    unsigned long buildNumber;
    RtlGetNtVersionNumbers(&majorVersion, nullptr, &buildNumber);
    buildNumber = buildNumber & 0x0FFFFFFF;
    return majorVersion == 10 && buildNumber >= 22000;
}
} // namespace Direct2D_UI::Win32Utils