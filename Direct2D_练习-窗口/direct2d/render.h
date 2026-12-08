#pragma once
#include "../direct3d/entry.h"
#include "interface.h"
#include "dwrite.h"

#include <type_traits>
#include <Windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

namespace Direct2D_UI::Direct2D {
template <class T>
    requires std::is_base_of_v<ID2D1Resource, T>
class D2DResource : public D2DInterface<T> {
  protected:
    using D2DInterface<T>::SetLastResult;

  public:
    D2DResource() = default;
    explicit D2DResource(
        ID2D1HwndRenderTarget* target
    ) {
        if (target == nullptr) {
            SetLastResult(E_INVALIDARG);
        }

        _renderTarget = target;
        SetLastResult(S_OK);
    }

    void Move(
        D2DResource& destination
    ) {
        __super::Move(destination);
        destination._renderTarget = _renderTarget;

        _renderTarget = nullptr;
    }

  protected:
    auto* GetRenderTarget() { return _renderTarget; }

  private:
    ID2D1HwndRenderTarget* _renderTarget = nullptr;
};

class SolidColorBrush {
  public:
    SolidColorBrush()                                      = default;
    SolidColorBrush(const SolidColorBrush&)                = delete;
    SolidColorBrush& operator=(const SolidColorBrush&)     = delete;
    SolidColorBrush(SolidColorBrush&&) noexcept            = default;
    SolidColorBrush& operator=(SolidColorBrush&&) noexcept = default;

    explicit SolidColorBrush(
        const ComPtr<ID2D1DeviceContext>& deviceContext
    ) {
        if (deviceContext) {
            deviceContext->CreateSolidColorBrush(D2D1::ColorF(0, 0.f), &_this);
        }
    }
    SolidColorBrush(
        const ComPtr<ID2D1DeviceContext>& deviceContext, const D2D1::ColorF& color
    ) {
        if (deviceContext) {
            deviceContext->CreateSolidColorBrush(color, &_this);
        }
    };

    auto operator&() noexcept { return &_this; }
         operator bool() const { return _this; }

    auto GetPointer() const { return _this.Get(); }
    bool IsValid() const { return _this; }

    void Discard() { _this.Reset(); }

    _Success_(return == true)
    bool SetColor(
        const D2D1::ColorF& color
    ) const {
        if (!IsValid()) {
            return false;
        }

        _this->SetColor(color);
        return true;
    }

    D2D1_COLOR_F GetColor() const {
        if (!IsValid()) {
            return D2D1::ColorF{NULL};
        }

        return _this->GetColor();
    }

  private:
    ComPtr<ID2D1SolidColorBrush> _this;
};

// Todo: Graphics 构造问题
class Graphics {
  public:
    Graphics()                               = default;
    ~Graphics()                              = default;
    Graphics(const Graphics&)                = delete;
    Graphics& operator=(const Graphics&)     = delete;
    Graphics(Graphics&&) noexcept            = default;
    Graphics& operator=(Graphics&&) noexcept = default;
    explicit Graphics(const ComPtr<ID2D1DeviceContext>& deviceContext) : _this(deviceContext) {};

    explicit operator bool() { return _this; }
    bool     IsValid() { return _this; }

    auto& GetDeviceContext() { return _this; }

    void Discard() { _this.Reset(); }

    _Success_(
        return == true
    ) bool Clear() {
        if (!IsValid()) {
            return false;
        }

        _this->Clear();
        return true;
    }

    _Success_(return == true)
    bool Clear(
        const D2D1::ColorF& color
    ) {
        if (!IsValid()) {
            return false;
        }

        _this->Clear(color);
        return true;
    }

    _Success_(return == true)
    bool CreateSolidColorBrush(
        SolidColorBrush& out
    ) const {
        return out = Direct2D::SolidColorBrush{_this};
    };

    _Success_(return == true)
    bool CreateSolidColorBrush(
        const D2D1::ColorF& color, SolidColorBrush& out
    ) const {
        return out = Direct2D::SolidColorBrush{_this, color};
    };

    D2D1::Matrix3x2F GetTransform() {
        D2D1_MATRIX_3X2_F matrix = D2D1::Matrix3x2F::Identity();
        if (IsValid()) {
            _this->GetTransform(&matrix);
        }

        return *D2D1::Matrix3x2F::ReinterpretBaseType(&matrix);
    }

    _Success_(return == true)
    bool SetTransform(const D2D1_MATRIX_3X2_F& matrix) {
        if (!IsValid()) {
            return false;
        }

        _this->SetTransform(matrix);
        return true;
    }

    _Success_(return == true)
    bool PushAxisAlignedClip(
        const D2D1_RECT_F& rect
    ) {
        if (!IsValid()) {
            return false;
        }

        _this->PushAxisAlignedClip(rect, D2D1_ANTIALIAS_MODE_ALIASED);
        return true;
    }

    _Success_(
        return == true
    ) bool PopAxisAlignedClip() {
        if (!IsValid()) {
            return false;
        }

        _this->PopAxisAlignedClip();
        return true;
    }

    _Success_(return == true)
    bool FillRectangle(
        const D2D1_RECT_F& rect, _In_ SolidColorBrush& brush
    ) {
        if (!IsValid() || !brush) {
            return false;
        }

        _this->FillRectangle(rect, brush.GetPointer());
        return true;
    }

    _Success_(return == true)
    bool DrawText(
        _In_ const std::wstring& text, _In_ const D2D1_RECT_F& rect, _In_ TextFormat& format, _In_ SolidColorBrush& brush
    ) {
        if (!format.IsValid() || !brush.IsValid()) {
            return false;
        }

        _this->DrawTextW(text.c_str(), (uint32_t)text.length(), format.GetPointer(), rect, brush.GetPointer());
        return true;
    }

    _Success_(return == true)
    bool DrawTextLayout(
        const D2D1_POINT_2F& position, _In_ TextLayout& layout, _In_ const SolidColorBrush& brush
    ) {
        if (!IsValid() || !layout.IsValid() || !brush.IsValid()) {
            return false;
        }

        _this->DrawTextLayout(position, layout.GetPointer(), brush.GetPointer());
        return true;
    }

  private:
    ComPtr<ID2D1DeviceContext> _this;
};

class VisualContext {
  public:
    VisualContext() = default;

    auto& GetGraphics() { return _graphics; }

    _Success_(
        return == S_OK
    )  HRESULT AttachWindow(
        HWND window
    ) {
        auto& dcomp = Internal::DirectComposition::GetInstance();
        _lastError  = dcomp.GetDirect2dDevice()->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &_deviceContext);
        if (FAILED(_lastError)) {
            return _lastError;
        }

        _graphics = Graphics{_deviceContext};

        _lastError = dcomp.GetDirectComposition()->CreateTargetForHwnd(window, TRUE, &_directCompositionTarget);
        if (FAILED(_lastError)) {
            return _lastError;
        }

        _lastError = dcomp.GetDirectComposition()->CreateVisual(&_directCompositionVisual);
        if (FAILED(_lastError)) {
            return _lastError;
        }

        _lastError = _directCompositionTarget->SetRoot(_directCompositionVisual.Get());
        if (FAILED(_lastError)) {
            return _lastError;
        }

        _directCompositionVisual->SetOffsetX(0.f);
        _directCompositionVisual->SetOffsetY(0.f);

        // Comment: 基于现有的窗口绘制方式，直接获取整个窗口尺寸
        _window = window;
        RECT rect;
        GetWindowRect(window, &rect);
        CreateSurface({.width = (uint32_t)(rect.right - rect.left), .height = (uint32_t)(rect.bottom - rect.top)});
        return dcomp.GetDirectComposition()->Commit();
    }

    _Success_(
        return == S_OK
    ) HRESULT DetachWindow() {
        if (_window == nullptr) {
            return E_UNEXPECTED;
        }

        auto& dcomp = Internal::DirectComposition::GetInstance();
        _directCompositionTarget.Reset();
        _directCompositionVisual.Reset();
        _directCompositionSurface.Reset();
        _deviceContext.Reset();

        if (dcomp.GetDirectComposition()) {
            dcomp.GetDirectComposition()->Commit();
        }

        return S_OK;
    }

    _Success_(
        return == S_OK
    )  HRESULT CreateSurface(
        const D2D1_SIZE_U& size
    ) {
        const auto&                  dcomp = Internal::DirectComposition::GetInstance().GetDirectComposition();
        ComPtr<IDCompositionSurface> surface;
        _lastError = dcomp->CreateSurface(size.width, size.height, DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_ALPHA_MODE_PREMULTIPLIED, &surface);
        if (FAILED(_lastError)) {
            return _lastError;
        }

        _lastError = _directCompositionVisual->SetContent(surface.Get());
        if (FAILED(_lastError)) {
            return _lastError;
        }

        _surfaceSize              = size;
        _directCompositionSurface = surface;
        return S_OK;
    };

    _Success_(
        return == S_OK
    ) HRESULT BeginDraw() {
        if (!_directCompositionSurface) {
            return E_FAIL;
        }

        POINT                offset;
        ComPtr<IDXGISurface> dxgiSurface;

        if (FAILED(_directCompositionSurface->BeginDraw(nullptr, IID_PPV_ARGS(&dxgiSurface), &offset))) {
            return E_FAIL;
        }

        const auto dpi = (float_t)GetDpiForWindow(_window);

        D2D1_BITMAP_PROPERTIES1 props{};
        props.pixelFormat   = {DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED};
        props.dpiX          = dpi;
        props.dpiY          = dpi;
        props.bitmapOptions = D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW;

        ComPtr<ID2D1Bitmap1> target;
        if (FAILED(_deviceContext->CreateBitmapFromDxgiSurface(dxgiSurface.Get(), &props, &target))) {
            _directCompositionSurface->EndDraw();
            return E_FAIL;
        }

        _deviceContext->SetTarget(target.Get());
        _deviceContext->SetDpi(dpi, dpi);
        _deviceContext->BeginDraw();

        const float k = 96.0f / dpi;
        _deviceContext->SetTransform(D2D1::Matrix3x2F::Translation((float_t)offset.x * k, (float_t)offset.y * k));

        // const D2D1_RECT_F rc = D2D1::RectF(0.0f, 0.0f, (float_t)_surfaceSize.width * k, (float_t)_surfaceSize.height * k);
        return S_OK;
    }

    _Success_(
        return == S_OK
    ) HRESULT BeginDraw(const RECT& invalidRect) {
        if (!_directCompositionSurface) {
            return E_FAIL;
        }

        POINT                offset;
        ComPtr<IDXGISurface> dxgiSurface;

        if (Direct2D::IsEmpty(invalidRect)) {
            if (FAILED(_directCompositionSurface->BeginDraw(nullptr, IID_PPV_ARGS(&dxgiSurface), &offset))) {
                return E_FAIL;
            }
        } else {
            Direct2D::IntersectRectL(invalidRect, {0, 0, (int32_t)_surfaceSize.width, (int32_t)_surfaceSize.height});

            if (FAILED(_directCompositionSurface->BeginDraw(&invalidRect, IID_PPV_ARGS(&dxgiSurface), &offset))) {
                return E_FAIL;
            }
        }

        const auto dpi = (float_t)GetDpiForWindow(_window);

        D2D1_BITMAP_PROPERTIES1 props{};
        props.pixelFormat   = {DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED};
        props.dpiX          = dpi;
        props.dpiY          = dpi;
        props.bitmapOptions = D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW;

        ComPtr<ID2D1Bitmap1> target;
        if (FAILED(_deviceContext->CreateBitmapFromDxgiSurface(dxgiSurface.Get(), &props, &target))) {
            _directCompositionSurface->EndDraw();
            return E_FAIL;
        }

        _deviceContext->SetTarget(target.Get());
        _deviceContext->SetDpi(dpi, dpi);
        _deviceContext->BeginDraw();

        const float k = 96.0f / dpi;
        _deviceContext->SetTransform(D2D1::Matrix3x2F::Translation((float_t)offset.x * k, (float_t)offset.y * k));

        // const D2D1_RECT_F rc = D2D1::RectF(0.0f, 0.0f, (float_t)_surfaceSize.width * k, (float_t)_surfaceSize.height * k);
        return S_OK;
    }

    _Success_(
        return == S_OK
    ) HRESULT EndDraw() const {
        const auto result = _deviceContext->EndDraw();
        _directCompositionSurface->EndDraw();
        _deviceContext->SetTarget(nullptr);

        return result;
    }

    _Success_(
        return == S_OK
    ) HRESULT Commit() const {
        return Internal::DirectComposition::GetInstance().GetDirectComposition()->Commit();
    }

    HRESULT     _lastError   = S_OK;
    HWND        _window      = nullptr;
    D2D1_SIZE_U _surfaceSize = {0, 0};

    Graphics                     _graphics;
    ComPtr<ID2D1DeviceContext>   _deviceContext;
    ComPtr<IDCompositionTarget>  _directCompositionTarget;
    ComPtr<IDCompositionVisual>  _directCompositionVisual;
    ComPtr<IDCompositionSurface> _directCompositionSurface;
};
}; // namespace Direct2D_UI::Direct2D