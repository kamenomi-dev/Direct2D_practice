#pragma once
#ifdef _DEBUG
#include "direct2d/interface.h"
#include <Windows.h>
#include <string>
#include <format>

#define PRINT_MOUSE_EVENT Debug_PrintMouseEvent

extern inline void Debug_PrintMouseEvent(
    void* pStatus
) {
    struct MouseStatus {
        enum class Types : unsigned char {
            Left = 0,
            Right,
            Middle
        };

        D2D1_POINT_2L position       = {0, 0};
        Types         mouse_type     = Types::Left;
        bool          is_up          = false;
        bool          is_down        = false;
        bool          is_doubleclick = false;
        bool          is_move        = false;
        bool          is_nonclient   = false;
        char          hittest_result = 0;
        D2D1_POINT_2L delta_drag     = {0, 0};
    };

    if (pStatus == nullptr) {
        return;
    }

    const auto status = *(MouseStatus*)pStatus;

    std::wstring mouseType = L"Middle";
    if (status.mouse_type == MouseStatus::Types::Left) {
        mouseType = L"Left";
    } else if (status.mouse_type == MouseStatus::Types::Right) {
        mouseType = L"Right";
    }

    std::wstring operation;
    if (status.is_up) operation = L"up";
    if (status.is_down) operation = L"down";
    if (status.is_doubleclick) operation = L"doubleClick";
    if (status.is_move) operation += L"and moving";

    std::wstring inNonclient = L"within nonclient";
    if (!status.is_nonclient) {
        inNonclient = L"within client";
    }

    const auto result = std::format(L"MouseEvent | x={} y={} | {} {} {} |\n", status.position.x, status.position.y, mouseType, operation, inNonclient);
    OutputDebugStringW(result.c_str());
}

#else
#define PRINT_MOUSE_EVENT
#endif // _DEBUG