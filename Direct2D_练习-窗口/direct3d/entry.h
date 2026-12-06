#pragma once
#include <cassert>
#include <windows.h>
#include <d3d11.h>
#include <d2d1_1.h>
#include <dcomp.h>
#include <wrl/client.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dcomp.lib")

using Microsoft::WRL::ComPtr;

namespace Direct2D_UI::Internal {
class DirectComposition final {
  public:
    static auto& GetInstance() {
        static DirectComposition factory{};
        return factory;
    }

    DirectComposition() {
        _lastError = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &_d3dDevice, nullptr, nullptr);
        assert(_lastError == S_OK);

        _lastError = _d3dDevice.As(&_dxgiDevice);
        assert(_lastError == S_OK);

        _lastError = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_PPV_ARGS(&_d2dFactory));
        assert(_lastError == S_OK);

        _lastError = _d2dFactory->CreateDevice(_dxgiDevice.Get(), &_d2dDevice);
        assert(_lastError == S_OK);

        _lastError = DCompositionCreateDevice3(_dxgiDevice.Get(), IID_PPV_ARGS(&_directComposition));
        assert(_lastError == S_OK);
    }

    ~DirectComposition() {
        if (_directComposition) {
            _directComposition->Commit();
            _directComposition->WaitForCommitCompletion();
        }
    }

    auto& GetDirectComposition() { return _directComposition; }
    auto& GetDirect2dDevice() { return _d2dDevice; }

  private:
    ComPtr<ID3D11Device>        _d3dDevice;
    ComPtr<IDXGIDevice>         _dxgiDevice;
    ComPtr<ID2D1Factory1>       _d2dFactory;
    ComPtr<ID2D1Device>         _d2dDevice;
    ComPtr<IDCompositionDevice> _directComposition;
    HRESULT                     _lastError = S_OK;
};
} // namespace Direct2D_UI::Internal