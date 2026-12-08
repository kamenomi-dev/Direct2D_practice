#pragma once
#include "component.h"
#include "../direct2d/theme_manager.h"

#include <string>

namespace Direct2D_UI {
class BaseWindow;
}

namespace Direct2D_UI::Components {
struct SharedWindowProperties {
    HWND         WindowHandle = nullptr;
    std::wstring Title;
    UINT         WindowFrameState = SIZE_RESTORED; // using as SIZE_

    D2D1::ColorF TextColor       = {0xFFFFFF, 1.f};
    D2D1::ColorF CaptionColor    = {0x252527, 1.f};
    D2D1::ColorF BackgroundColor = {0x28282B, 1.f};
};

class Window final : public Component {
  public:
    Window() = delete;
    explicit Window(IWindow* logicWindow) : _logicWindow(logicWindow) {};

    bool IsMaximized() const { return _windowProperties.WindowFrameState == SIZE_MAXIMIZED; }

    D2D1_POINT_2F GetAbsolutePosition() override { return {0, 0}; };

    static D2D1::ColorF& GetTextColor() { return ThemeManager::GetSingleton().GetTheme().text_color; }
    static D2D1::ColorF& GetCaptionColor() { return ThemeManager::GetSingleton().GetTheme().caption_color; }
    static D2D1::ColorF& GetBackgroundColor() { return ThemeManager::GetSingleton().GetTheme().background_color; }

    HWND GetRenderTargetWindow() {
        if (_logicWindow) {
            return _logicWindow->GetWindow();
        }
        return nullptr;
    };

    void SetSize(
        const D2D1_SIZE_F& size
    ) override {
        _rectangle.SetSize(size);
    };

    void Invalidate(
        const D2D1_RECT_F& rect
    ) override {
        const auto transRect = Direct2D::RectFToL(rect);
        if (const auto window = GetRenderTargetWindow()) {
            _logicWindow->Notify(IWindow_NotifyMessage::InvalidateRectangle, NULL, (LPARAM)&transRect);
        }
    }

    void UpdateRenderTarget(
        _In_ Direct2D::Graphics& source
    ) override {
        OnDiscard();
        OnCreate(source);

        for (const auto& child : GetChildren()) {
            child->UpdateRenderTarget(source);
        }
    }

    void OnCreate(
        Direct2D::Graphics& graphics
    ) override {
        graphics.CreateSolidColorBrush(_nativeBrush);
    }
    void OnDiscard() override { _nativeBrush.Discard(); }

    inline void FillRectangleOnce(
        _In_ Direct2D::Graphics& graphics, _In_ const D2D1_RECT_F& rect, _In_ const D2D1::ColorF& color
    ) {
        _nativeBrush.SetColor(color);
        graphics.FillRectangle(rect, _nativeBrush);
    }

    bool Render(
        Direct2D::Graphics& graphics
    ) override {
        auto rect = D2D1::RectF(0, 0, (float)GetSize().width, (float)GetSize().height);
        FillRectangleOnce(graphics, rect, GetBackgroundColor());

        // Caption

        rect.bottom = (float)(Direct2D_UI::Window::ConstScale::WINDOW_CAPTION_HEIGHT);
        FillRectangleOnce(graphics, rect, GetCaptionColor());

        _nativeBrush.SetColor(GetTextColor());
        Direct2D::Resource::ResourceManager::GeneralFont_Normal.SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        Direct2D::Resource::ResourceManager::GeneralFont_Normal.SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        graphics.DrawText(_logicWindow->GetWindowTitle(), rect, Direct2D::Resource::ResourceManager::GeneralFont_Normal, _nativeBrush);

        rect.right -= 3 * Direct2D_UI::Window::ConstScale::WINDOW_CONTROL_PANEL_BUTTON_WIDTH;

        graphics.DrawTextLayout(
            {.x = rect.right, .y = 0.f},
            IsMaximized() ? Direct2D::Resource::ResourceManager::MaximumControlPanelLayout : Direct2D::Resource::ResourceManager::NormalControlPanelLayout,
            _nativeBrush
        );

        const auto width  = (float)Direct2D_UI::Window::ConstScale::WINDOW_CONTROL_PANEL_BUTTON_WIDTH;
        const auto height = (float)Direct2D_UI::Window::ConstScale::WINDOW_CONTROL_PANEL_BUTTON_HEIGHT;
        rect.right        = GetSize().width;
        rect.bottom       = height;

        const auto& mouse = _mouseStatus;
        if (mouse.hittest_result == HTCLOSE || mouse.hittest_result == HTZOOM || mouse.hittest_result == HTREDUCE) {
            if (mouse.hittest_result == HTCLOSE) {
                rect.left  = GetSize().width - width * 1;
                rect.right = GetSize().width - width * 0;
            }

            if (mouse.hittest_result == HTZOOM) {
                rect.left  = GetSize().width - width * 2;
                rect.right = GetSize().width - width * 1;
            }

            if (mouse.hittest_result == HTREDUCE) {
                rect.left  = GetSize().width - width * 3;
                rect.right = GetSize().width - width * 2;
            }

            _nativeBrush.SetColor(D2D1::ColorF{D2D1::ColorF::GhostWhite, 0.5});

            if (mouse.is_down) {
                _nativeBrush.SetColor(D2D1::ColorF{D2D1::ColorF::GhostWhite, 0.25});
            }

            graphics.FillRectangle(rect, _nativeBrush);
        }
        return true;
    }

    void MessageProcedure(
        _In_ ComponentEvent* event
    ) override {
        if (event == nullptr) {
            return;
        }

        if (const auto* renderTargetUpdatedEvent = (const ComponentRenderTargetUpdatedEvent*)event; event->type == EventTypes::RenderTargetUpdated) {
            UpdateRenderTarget(*renderTargetUpdatedEvent->graphics);
            return;
        }

        if (const auto* mouseEvent = (ComponentMouseEvent*)event; event->type == EventTypes::Mouse) {
            if (mouseEvent->status.hittest_result != HTCLIENT || _mouseStatus.hittest_result != HTCLIENT) {
                _logicWindow->Notify(IWindow_NotifyMessage::InvalidateRectangle, NULL, NULL);
            }

            _mouseStatus = mouseEvent->status;
        }

        return __super::MessageProcedure(event);
    }

  private:
    MouseStatus _mouseStatus;
    IWindow*    _logicWindow;

  private:
    friend class Direct2D_UI::BaseWindow;
    SharedWindowProperties _windowProperties;

    Direct2D::SolidColorBrush _nativeBrush;
};
} // namespace Direct2D_UI::Components