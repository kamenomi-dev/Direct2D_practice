#pragma once
#include "component.h"
#include "../direct2d/dwrite.h"
#include "../direct2d/resource_manager.h"

namespace Direct2D_UI::Components {
// Notice: 这里的标签组件实现基于 TextLayout，所以说，如果更改了文本内容，需要重新设置样式的。
class DurableLabel : public Component {
  public:
    DurableLabel()           = default;
    ~DurableLabel() override = default;

    void OnCreate(
        Direct2D::Graphics& graphics
    ) override {
        graphics.CreateSolidColorBrush(_textColor, _textBrush);
    };
    void OnDiscard() override { _textBrush.Discard(); };

    bool Render(
        Direct2D::Graphics& graphics, const uint32_t& dpi
    ) override {
        graphics.DrawTextLayout({0.f, 0.f}, _layout, _textBrush);
        return true;
    };

    std::wstring_view GetContent() const { return _content; }
    auto              GetTextColor() const { return _textBrush.GetColor(); }

    void SetContent(
        std::wstring_view newContent
    ) {
        _layout.Discard();

        _content = newContent;
        _layout  = DWrite::TextLayout{_content, Direct2D::Resource::ResourceManager::GeneralFont_Normal, GetComponentSize()};
    }

    void SetTextColor(
        const D2D1::ColorF& color
    ) {
        _textColor = color;
        _textBrush.SetColor(color);
    }

    _Success_(return == true)
    bool SetCharacterSpacing(
        float leadingSpacing, float trailingSpacing, float minimumAdvanceWidth, const DWRITE_TEXT_RANGE& range
    ) {
        const auto result = _layout.SetCharacterSpacing(leadingSpacing, trailingSpacing, minimumAdvanceWidth, range);

        return result;
    }

    _Success_(return == true)
    bool SetParagraphAlignment(
        const DWRITE_PARAGRAPH_ALIGNMENT& align
    ) {
        const auto result = _layout.SetParagraphAlignment(align);
        return result;
    }

    _Success_(return == true)
    bool SetTextAlignment(
        const DWRITE_TEXT_ALIGNMENT& align
    ) {
        const auto result = _layout.SetTextAlignment(align);
        return result;
    }

    _Success_(return == true)
    bool SetWordWrapping(
        const DWRITE_WORD_WRAPPING& wordWrapping
    ) {
        const auto result = _layout.SetWordWrapping(wordWrapping);
        return result;
    }

  private:
    D2D1::ColorF _textColor = D2D1::ColorF::White;

    // Comment: 这个组件内容默认是空的，无需构造空的TextLayout.
    DWrite::TextLayout        _layout;
    Direct2D::SolidColorBrush _textBrush;
    std::wstring              _content;
};

class Label : public Component {
  public:
    Label()           = default;
    ~Label() override = default;

    void OnCreate(
        Direct2D::Graphics& graphics
    ) override {
        graphics.CreateSolidColorBrush(_textColor, _textBrush);
    };
    void OnDiscard() override { _textBrush.Discard(); };

    bool Render(
        Direct2D::Graphics& graphics, const uint32_t& dpi
    ) override {
        graphics.DrawText(_content, Direct2D::PointAndSizeFToRectF({0, 0}, GetComponentSize()), _format, _textBrush);
        return true;
    };

    std::wstring_view GetContent() const { return _content; }
    auto              GetTextColor() const { return _textBrush.GetColor(); }

    void SetContent(
        std::wstring_view newContent
    ) {
        _content = newContent;
    }

    void SetTextColor(
        const D2D1::ColorF& color
    ) {
        _textColor = color;
        _textBrush.SetColor(color);
    }

    _Success_(return == true)
    bool SetParagraphAlignment(
        const DWRITE_PARAGRAPH_ALIGNMENT& align
    ) {
        const auto result = _format.SetParagraphAlignment(align);
        return result;
    }

    _Success_(return == true)
    bool SetTextAlignment(
        const DWRITE_TEXT_ALIGNMENT& align
    ) {
        const auto result = _format.SetTextAlignment(align);
        return result;
    }

    _Success_(return == true)
    bool SetWordWrapping(
        const DWRITE_WORD_WRAPPING& wordWrapping
    ) {
        const auto result = _format.SetWordWrapping(wordWrapping);
        return result;
    }

  private:
    D2D1::ColorF _textColor = D2D1::ColorF::White;

    DWrite::TextFormat        _format = DWrite::TextFormat{L"Segoe UI", DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 20.f};
    Direct2D::SolidColorBrush _textBrush;
    std::wstring              _content;
};
} // namespace Direct2D_UI::Components