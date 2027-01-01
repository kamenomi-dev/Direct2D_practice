#pragma once
#include "interface.h"
#include "../direct_x.h"

#include <string>
#include <dwrite.h>
#include <dwrite_1.h>

namespace Direct2D_UI::DWrite {
class TextFormat final {
  public:
    TextFormat()                                 = default;
    TextFormat(const TextFormat&)                = delete;
    TextFormat& operator=(const TextFormat&)     = delete;
    TextFormat(TextFormat&&) noexcept            = default;
    TextFormat& operator=(TextFormat&&) noexcept = default;

    explicit TextFormat(
        const std::wstring& fontFamily, DWRITE_FONT_WEIGHT weight, DWRITE_FONT_STYLE style, DWRITE_FONT_STRETCH stretch, float_t size
    ) {
        _lastError = Internal::Backend::GetInstance().GetDWriteFactory()->CreateTextFormat(fontFamily.c_str(), nullptr, weight, style, stretch, size, L"", &_this);
        assert(_lastError == S_OK);
    };

    auto operator&() noexcept { return &_this; }
         operator bool() const { return _this; }

    auto Get() const { return _this; }
    auto GetPointer() const { return _this.Get(); }
    bool IsValid() const { return _this; }

    void Discard() {
        _this.Reset();
        _lastError = S_OK;
    }

    _Success_(return == S_OK)
    HRESULT SetTextAlignment(
        const DWRITE_TEXT_ALIGNMENT& textAlignment
    ) {
        if (!IsValid()) {
            return _lastError = E_FAIL;
        }

        return _lastError = _this->SetTextAlignment(textAlignment);
    }

    _Success_(return == S_OK)
    HRESULT SetParagraphAlignment(
        const DWRITE_PARAGRAPH_ALIGNMENT& paragraphAlignment
    ) {
        if (!IsValid()) {
            return _lastError = E_FAIL;
        }

        return _lastError = _this->SetParagraphAlignment(paragraphAlignment);
    }

    _Success_(return == S_OK)
    HRESULT SetWordWrapping(
        const DWRITE_WORD_WRAPPING& wordWrapping
    ) {
        if (!IsValid()) {
            return _lastError = E_FAIL;
        }

        return _lastError = _this->SetWordWrapping(wordWrapping);
    }

  private:
    ComPtr<IDWriteTextFormat> _this;
    HRESULT                   _lastError = S_OK;
};

class TextLayout final {
  public:
    TextLayout()                                 = default;
    TextLayout(const TextLayout&)                = delete;
    TextLayout& operator=(const TextLayout&)     = delete;
    TextLayout(TextLayout&&) noexcept            = default;
    TextLayout& operator=(TextLayout&&) noexcept = default;

    explicit TextLayout(
        const std::wstring& string, _In_ const TextFormat& textFormat, D2D1_SIZE_F maximum
    ) {
        _lastError = Internal::Backend::GetInstance().GetDWriteFactory()->CreateTextLayout(
            string.c_str(), (uint32_t)string.size(), textFormat.GetPointer(), maximum.width, maximum.height, &_this
        );
        assert(_lastError == S_OK);
    };

    auto operator&() noexcept { return &_this; }
         operator bool() const { return _this; }

    auto Get() const { return _this; }
    auto GetPointer() const { return _this.Get(); }
    bool IsValid() const { return _this; }

    void Discard() { _this.Reset(); }

    _Success_(return == S_OK)
    HRESULT SetCharacterSpacing(
        float_t leadingSpacing, float_t trailingSpacing, float_t minimumAdvanceWidth, const DWRITE_TEXT_RANGE& range
    ) {
        if (!IsValid()) {
            return _lastError = E_FAIL;
        }

        ComPtr<IDWriteTextLayout1> temp;
        if (FAILED(_this.As(&temp))) {
            return _lastError = E_NOINTERFACE;
        }

        return _lastError = temp->SetCharacterSpacing(leadingSpacing, trailingSpacing, minimumAdvanceWidth, range);
    }

    _Success_(return == S_OK)
    HRESULT SetTextAlignment(
        const DWRITE_TEXT_ALIGNMENT& textAlignment
    ) {
        if (!IsValid()) {
            return _lastError = E_FAIL;
        }

        return _lastError = _this->SetTextAlignment(textAlignment);
    }

    _Success_(return == S_OK)
    HRESULT SetParagraphAlignment(
        const DWRITE_PARAGRAPH_ALIGNMENT& paragraphAlignment
    ) {
        if (!IsValid()) {
            return _lastError = E_FAIL;
        }

        return _lastError = _this->SetParagraphAlignment(paragraphAlignment);
    }

    _Success_(return == S_OK)
    HRESULT SetWordWrapping(
        const DWRITE_WORD_WRAPPING& wordWrapping
    ) {
        if (!IsValid()) {
            return _lastError = E_FAIL;
        }

        return _lastError = _this->SetWordWrapping(wordWrapping);
    }

  private:
    ComPtr<IDWriteTextLayout> _this;
    HRESULT                   _lastError = S_OK;
};
} // namespace Direct2D_UI::DWrite