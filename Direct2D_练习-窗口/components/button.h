#pragma once
#include "component.h"
#include "label.h"
#include "../direct2d/dwrite.h"
#include "../direct2d/resource_manager.h"

namespace Direct2D_UI::Components {
class Button : public DurableLabel {
  public:
    Button()           = default;
    ~Button() override = default;

    void OnCreate(
        Direct2D::Graphics& graphics
    ) override {
        graphics.CreateSolidColorBrush(D2D1::ColorF::DarkGoldenrod, _backgroundBrush);
        __super::OnCreate(graphics);
    };
    void OnDiscard() override {
        _backgroundBrush.Discard();
        __super::OnDiscard();
    };

    bool Render(
        Direct2D::Graphics& graphics, const uint32_t& dpi
    ) override {
        if (IsHovering()) {
            _backgroundBrush.SetColor(D2D1::ColorF::DarkGoldenrod);
        } else {
            _backgroundBrush.SetColor(D2D1::ColorF::BurlyWood);
        }

        graphics.FillRectangle({0, 0, GetComponentSize().width, GetComponentSize().height}, _backgroundBrush);
        __super::Render(graphics, dpi);

        return true;
    };

  private:
    Direct2D::SolidColorBrush _backgroundBrush;
};
} // namespace Direct2D_UI::Components