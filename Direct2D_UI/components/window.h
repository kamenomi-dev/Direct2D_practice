#pragma once
#include "component.h"
#include "../direct2d/theme_manager.h"

#include <string>

namespace Direct2D_UI::Components {
class Window final : public Component {
  public:
    Window() = delete;
    explicit Window(IWindow* logicWindow) : _logicWindow(logicWindow) {};

    void OnCreate(
        Direct2D::Graphics& graphics
    ) override {
        graphics.CreateSolidColorBrush(_nativeBrush);
    }
    void OnDiscard() override { _nativeBrush.Discard(); }

    bool IsMaximized() const { return _logicWindow && _logicWindow->IsMaximized(); }

    D2D1_POINT_2F GetComponentAbsolutePosition() override { return {0, 0}; };

    static D2D1::ColorF& GetTextColor() { return ThemeManager::GetSingleton().GetTheme().text_color; }
    static D2D1::ColorF& GetCaptionColor() { return ThemeManager::GetSingleton().GetTheme().caption_color; }
    static D2D1::ColorF& GetBackgroundColor() { return ThemeManager::GetSingleton().GetTheme().background_color; }

    HWND GetWindow() {
        if (_logicWindow) {
            return _logicWindow->GetWindow();
        }
        return nullptr;
    };
    IWindow* GetLogicWindow() { return _logicWindow; }

    void SetComponentSize(
        const D2D1_SIZE_F& size
    ) override {
        _rectangle.SetSize(size);
    };

    void Invalidate(
        const D2D1_RECT_F& rect
    ) override {
        if (const auto window = GetWindow()) {
            _logicWindow->Notify(IWindow_NotifyMessage::InvalidateRectangle, NULL, (LPARAM)&rect);
        }
    }

    inline void FillRectangleOnce(
        const _In_ Direct2D::Graphics& graphics, _In_ const D2D1_RECT_F& rect, _In_ const D2D1::ColorF& color
    ) {
        _nativeBrush.SetColor(color);
        graphics.FillRectangle(rect, _nativeBrush);
    }

    bool Render(
        Direct2D::Graphics& graphics, const uint32_t& dpi
    ) override {
        auto rect = D2D1::RectF(0, 0, GetComponentSize().width, GetComponentSize().height);

        if (!GetLogicWindow()->HasBackdrop()) {
            FillRectangleOnce(graphics, rect, GetBackgroundColor());
        }

        // --- Caption ---
        if (!_logicWindow->IsCaptionHidden()) {
            rect.bottom = (float)Direct2D_UI::Window::ConstScale::WINDOW_CAPTION_HEIGHT;
            FillRectangleOnce(graphics, rect, GetCaptionColor());

            const auto width  = (float)Direct2D_UI::Window::ConstScale::WINDOW_CONTROL_PANEL_BUTTON_WIDTH;
            const auto height = (float)Direct2D_UI::Window::ConstScale::WINDOW_CONTROL_PANEL_BUTTON_HEIGHT;
            rect.right        = GetComponentSize().width;
            rect.bottom       = height;

            const auto& mouse = _mouseStatus;
            if (mouse.hittest_result == HTCLOSE || mouse.hittest_result == HTZOOM || mouse.hittest_result == HTREDUCE) {
                if (mouse.hittest_result == HTCLOSE) {
                    rect.left  = GetComponentSize().width - width * 1;
                    rect.right = GetComponentSize().width - width * 0;
                } else if (mouse.hittest_result == HTZOOM) {
                    rect.left  = GetComponentSize().width - width * 2;
                    rect.right = GetComponentSize().width - width * 1;
                } else if (mouse.hittest_result == HTREDUCE) {
                    rect.left  = GetComponentSize().width - width * 3;
                    rect.right = GetComponentSize().width - width * 2;
                }

                _nativeBrush.SetColor(D2D1::ColorF{D2D1::ColorF::GhostWhite, 0.5});

                if (mouse.is_down) {
                    _nativeBrush.SetColor(D2D1::ColorF{D2D1::ColorF::GhostWhite, 0.25});
                }

                graphics.FillRectangle(rect, _nativeBrush);
            }

            _nativeBrush.SetColor(GetTextColor());
            rect.right = GetComponentSize().width - width * 3;

            graphics.DrawTextLayout(
                {.x = rect.right, .y = 0.f},
                IsMaximized() ? Direct2D::Resource::ResourceManager::MaximumControlPanelLayout : Direct2D::Resource::ResourceManager::NormalControlPanelLayout,
                _nativeBrush
            );

            rect.left = 0.f;
            Direct2D::Resource::ResourceManager::GeneralFont_Normal.SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            Direct2D::Resource::ResourceManager::GeneralFont_Normal.SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            graphics.DrawText(_logicWindow->GetWindowTitle(), rect, Direct2D::Resource::ResourceManager::GeneralFont_Normal, _nativeBrush);
        }
        return true;
    }

    bool MessageProcedure(
        _In_ ComponentEvent* event
    ) override {
        if (event == nullptr) {
            return true;
        }

        if (const auto* mouseEvent = (ComponentMouseEvent*)event; event->type == EventTypes::Mouse) {
            const bool changed = mouseEvent->status.hittest_result != _mouseStatus.hittest_result || mouseEvent->status.is_down != _mouseStatus.is_down;

            _mouseStatus = mouseEvent->status;
            if (changed) {
                const auto captionRect = D2D1::RectF(0.f, 0.f, GetComponentSize().width, (float)Direct2D_UI::Window::ConstScale::WINDOW_CAPTION_HEIGHT);
                _logicWindow->Notify(IWindow_NotifyMessage::InvalidateRectangle, NULL, (LPARAM)&captionRect);
            }

            const auto dpi         = (float)_logicWindow->GetDpi();
            const auto dipPosition = D2D1_POINT_2L{
                .x = (int32_t)(mouseEvent->status.position.x * 96.f / dpi),
                .y = (int32_t)(mouseEvent->status.position.y * 96.f / dpi),
            };

            if (const auto targetComponent = HitTest(dipPosition); targetComponent != nullptr) {
                ComponentMouseFocusEvent focusEvent{};
                focusEvent.type                     = EventTypes::Component_MouseFocus;
                focusEvent.current_focus_component  = targetComponent;
                focusEvent.previous_focus_component = _focusComponent;
                focusEvent.status                   = mouseEvent->status;

                targetComponent->MessageProcedure(&focusEvent);
                if (_focusComponent && _focusComponent != targetComponent) {
                    _focusComponent->MessageProcedure(&focusEvent);
                }

                _focusComponent = targetComponent;

                if (mouseEvent->status.is_up) {
                    ComponentMouseClickEvent clickEvent{};
                    clickEvent.type = EventTypes::Component_MouseClick;
                    targetComponent->MessageProcedure(&clickEvent);
                }
                return true;
            }

            if (_focusComponent != nullptr) {
                ComponentMouseFocusEvent focusEvent{};
                focusEvent.type                     = EventTypes::Component_MouseFocus;
                focusEvent.current_focus_component  = nullptr;
                focusEvent.previous_focus_component = _focusComponent;
                focusEvent.status                   = mouseEvent->status;

                _focusComponent->MessageProcedure(&focusEvent);
                _focusComponent = nullptr;
            }

            return true;
        }

        return __super::MessageProcedure(event);
    }

  private:
    MouseStatus _mouseStatus;
    IWindow*    _logicWindow;

    Component* _focusComponent = nullptr;

    Direct2D::SolidColorBrush _nativeBrush;
};
} // namespace Direct2D_UI::Components
