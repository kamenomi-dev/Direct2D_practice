#pragma once
#include "../win32_utils/theme.h"
#include "interface.h"

namespace Direct2D_UI {
namespace Definition {
struct Theme {
    D2D1::ColorF text_color       = NULL;
    D2D1::ColorF caption_color    = NULL;
    D2D1::ColorF background_color = NULL;
};
} // namespace Definition

// Singleton
class ThemeManager {
  private:
    ThemeManager() { SynchronizeThemeFromSystem(); };
    ~ThemeManager() = default;

  public:
    inline static Definition::Theme DarknessTheme{
        .text_color = {0xFFFFFF, 1.f},
          .caption_color = {0x252527, 1.f},
          .background_color = {0x28282B, 1.f}
    };

    inline static Definition::Theme LightnessTheme{
        .text_color = {0x000000, 1.f},
          .caption_color = {0xF3F3F3, 1.f},
          .background_color = {0xFFFFFF, 1.f}
    };

    static auto& GetSingleton() {
        static ThemeManager manager{};
        return manager;
    }

    void  SynchronizeThemeFromSystem() { _currentTheme = Win32Utils::IsSystemInDarknessTheme() ? DarknessTheme : LightnessTheme; }
    auto& GetTheme() { return _currentTheme; }

    // Comment: the theme manager doesn't play a critical role in refreshing the theme of window.
    void SetTheme(
        const Definition::Theme& _In_ theme
    ) {
        _currentTheme = theme;
    }

  private:
    Definition::Theme _currentTheme = {};
};
} // namespace Direct2D_UI
