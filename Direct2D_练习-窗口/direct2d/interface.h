#pragma once
#include <algorithm>
#include <type_traits>
#include <d2d1.h>
#pragma comment(lib, "d2d1.lib")

namespace Direct2D_UI::Direct2D {
inline D2D1_POINT_2F PointLToF(
    _In_ const D2D1_POINT_2L& point
) {
    return {.x = (float)point.x, .y = (float)point.y};
}

inline D2D1_SIZE_F SizeUToF(
    _In_ const D2D1_SIZE_U& size
) {
    return {.width = (float)size.width, .height = (float)size.height};
}

inline D2D1_RECT_L RectFToL(
    _In_ const D2D1_RECT_F& rect
) {
    return {
        .left   = (int32_t)rect.left,
        .top    = (int32_t)rect.top,
        .right  = (int32_t)rect.right,
        .bottom = (int32_t)rect.bottom,
    };
}

inline D2D1_RECT_F PointAndSizeFToRectF(
    _In_ const D2D1_POINT_2F& point, _In_ const D2D1_SIZE_F& size
) {
    return {
        .left   = point.x,
        .top    = point.y,
        .right  = point.x + size.width,
        .bottom = point.y + size.height,
    };
}

inline D2D1_RECT_L PointAndSizeFToRectL(
    _In_ const D2D1_POINT_2F& point, _In_ const D2D1_SIZE_F& size
) {
    return {
        .left   = (int32_t)point.x,
        .top    = (int32_t)point.y,
        .right  = (int32_t)point.x + (int32_t)size.width,
        .bottom = (int32_t)point.y + (int32_t)size.height,
    };
}

template <typename T>
inline bool IsEmpty(
    const T&
) {
    return false;
}

inline bool IsEmpty(
    const D2D1_RECT_F& rect
) {
    return rect.left == 0 && rect.top == 0 && rect.right == 0 && rect.bottom == 0;
}

inline bool IsEmpty(
    const D2D1_RECT_L& rect
) {
    return rect.left == 0 && rect.top == 0 && rect.right == 0 && rect.bottom == 0;
}

inline D2D1_RECT_F UnionRectF(
    _In_ const D2D1_RECT_F& first, _In_ const D2D1_RECT_F& second
) {
    return {
        .left   = (std::min)(first.left, second.left),
        .top    = (std::min)(first.top, second.top),
        .right  = (std::max)(first.right, second.right),
        .bottom = (std::max)(first.bottom, second.bottom),
    };
}

inline D2D1_RECT_L IntersectRectL(
    _In_ const D2D1_RECT_L& first, _In_ const D2D1_RECT_L& second
) {
    const auto intersection = D2D1_RECT_L{
        .left   = (std::max)(first.left, second.left),
        .top    = (std::max)(first.top, second.top),
        .right  = (std::min)(first.right, second.right),
        .bottom = (std::min)(first.bottom, second.bottom),
    };

    if (intersection.left >= intersection.right || intersection.top >= intersection.bottom) {
        return {};
    }

    return intersection;
}

template <class T>
    requires std::is_base_of_v<IUnknown, T>
class D2DInterface {
  public:
    D2DInterface() = default;
    ~D2DInterface() {
        if (GetPointer()) {
            _pointer->Release();
            _pointer = nullptr;
        }
    }

    D2DInterface(const D2DInterface&) = delete;
    D2DInterface(D2DInterface&&)      = delete;

    bool IsValid() { return _pointer != nullptr && _lastResult == S_OK; }

    auto*   GetPointer() { return _pointer; }
    auto*&  GetPointerRef() { return _pointer; }
    HRESULT GetLastResult() const { return _lastResult; }

    template <class U>
        requires std::is_base_of_v<T, U>
    _Success_(
        return
    ) bool As(_Out_ D2DInterface<U>& out) {
        if (GetPointer() == nullptr) {
            return false;
        }

        D2DInterface<U> transferredOut;
        if (FAILED(GetPointer()->QueryInterface(IID_PPV_ARGS(&transferredOut.GetPointerRef())))) {
            return false;
        }

        transferredOut.Move(out);
        return true;
    }

    virtual void AddRef(
        _Out_ D2DInterface<T>& out
    ) {
        GetPointer()->AddRef();
    }

    virtual void Move(
        D2DInterface<T>& destination
    ) {
        destination.SetPointer(GetPointer());
        destination.SetLastResult(GetLastResult());

        SetPointer(nullptr);
        SetLastResult(S_OK);
    }

    void Discard() {
        if (GetPointer()) {
            _pointer->Release();
            _pointer = nullptr;
        }
    }

  protected:
    void SetPointer(
        T* pointer
    ) {
        _pointer = pointer;
    }

    void SetLastResult(
        HRESULT result
    ) {
        _lastResult = result;
    }

  private:
    T*      _pointer    = nullptr;
    HRESULT _lastResult = S_OK;
};
} // namespace Direct2D_UI::Direct2D