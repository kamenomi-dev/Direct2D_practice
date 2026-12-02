#pragma once
#include "component.h"
#include "../direct2d/theme_manager.h"

#include <string>

namespace Direct2D_UI::Components {
struct SharedWindowProperties {
    std::wstring Title;
    UINT         WindowFrameState = SIZE_RESTORED; // using as SIZE_

    D2D1::ColorF TextColor       = {0xFFFFFF, 1.f};
    D2D1::ColorF CaptionColor    = {0x252527, 1.f};
    D2D1::ColorF BackgroundColor = {0x28282B, 1.f};
};

class Window final : public Component {
  public:
    Window() = default;

    bool IsMaximized() const { return _windowProperties.WindowFrameState == SIZE_MAXIMIZED; }

    D2D1_POINT_2F GetAbsolutePosition() { return {0, 0}; };

    static D2D1::ColorF& GetTextColor() { return ThemeManager::GetSingleton().GetTheme().text_color; }
    static D2D1::ColorF& GetCaptionColor() { return ThemeManager::GetSingleton().GetTheme().caption_color; }
    static D2D1::ColorF& GetBackgroundColor() { return ThemeManager::GetSingleton().GetTheme().background_color; }

    HWND GetRenderTargetWindow() {
        if (!_graphicsRef.IsValid()) {
            return nullptr;
        }

        return _graphicsRef.GetPointer()->GetHwnd();
    }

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
            InvalidateRect(window, &transRect, FALSE);
        }
    }

    _Success_(return == true)
    bool UpdateRenderDpi(
        float dpi
    ) {
        if (!_graphicsRef.IsValid()) {
            return false;
        }

        _graphicsRef.GetPointer()->SetDpi(dpi, dpi);
        return true;
    }

    void UpdateRenderTarget(
        _In_ Direct2D::Graphics& source
    ) override {
        _graphicsRef.Discard();
        OnDiscard();

        source.AddRef(_graphicsRef);
        OnCreate(_graphicsRef);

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
        graphics.DrawText(_windowProperties.Title, rect, Direct2D::Resource::ResourceManager::GeneralFont_Normal, _nativeBrush);

        rect.right -= 3 * Direct2D_UI::Window::ConstScale::WINDOW_CONTROL_PANEL_BUTTON_WIDTH;

        graphics.DrawTextLayout(
            {.x = rect.right, .y = 0.f},
            IsMaximized() ? Direct2D::Resource::ResourceManager::MaximumControlPanelLayout : Direct2D::Resource::ResourceManager::NormalControlPanelLayout,
            _nativeBrush
        );

        const auto width  = Direct2D_UI::Window::ConstScale::WINDOW_CONTROL_PANEL_BUTTON_WIDTH;
        const auto height = Direct2D_UI::Window::ConstScale::WINDOW_CONTROL_PANEL_BUTTON_HEIGHT;
        rect.right        = (float)GetSize().width;
        rect.bottom       = height;

        const auto& mouse = _mouseStatus;
        if (mouse.hittest_result == HTCLOSE || mouse.hittest_result == HTZOOM || mouse.hittest_result == HTREDUCE) {
            if (mouse.hittest_result == HTCLOSE) {
                rect.left  = (float)GetSize().width - width * 1;
                rect.right = (float)GetSize().width - width * 0;
            }

            if (mouse.hittest_result == HTZOOM) {
                rect.left  = (float)GetSize().width - width * 2;
                rect.right = (float)GetSize().width - width * 1;
            }

            if (mouse.hittest_result == HTREDUCE) {
                rect.left  = (float)GetSize().width - width * 3;
                rect.right = (float)GetSize().width - width * 2;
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

        if (auto* renderEvent = (ComponentRenderEvent*)event; event->type == EventTypes::Render) {
            renderEvent->graphics = &_graphicsRef;
        }

        if (const auto* renderTargetUpdatedEvent = (const ComponentRenderTargetUpdatedEvent*)event; event->type == EventTypes::RenderTargetUpdated) {
            UpdateRenderTarget(*renderTargetUpdatedEvent->newGraphics);
            return;
        }

        if (const auto* mouseEvent = (ComponentMouseEvent*)event; event->type == EventTypes::Mouse) {
            _mouseStatus = mouseEvent->status;
            return;
        }

        return __super::MessageProcedure(event);
    }

  private:
    Direct2D::Graphics _graphicsRef;
    MouseStatus        _mouseStatus;

  private:
    friend class Direct2D_UI::BaseWindow;
    SharedWindowProperties _windowProperties;

    Direct2D::SolidColorBrush _nativeBrush;
};
} // namespace Direct2D_UI::Components