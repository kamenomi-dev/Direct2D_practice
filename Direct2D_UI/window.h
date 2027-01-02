#pragma once
#include "debug.h"
#include "window_const_scale.h"
#include "direct2d/interface.h"
#include "direct2d/dwrite.h"
#include "direct2d/render.h"
#include "direct2d/theme_manager.h"
#include "direct2d/resource_manager.h"
#include "utils/timer_scheduler.h"
#include "win32_utils/theme.h"

#include <bitset>
#include <chrono>
#include <string>
#include <unordered_map>
#include <d2d1.h>
#include <Windows.h>

namespace Direct2D_UI {
enum class IWindow_NotifyMessage : uint8_t {
    InvalidateRectangle = 0,
};

class IWindow {
  public:
    IWindow()          = default;
    virtual ~IWindow() = default;

    virtual HWND          GetWindow() const         = 0;
    virtual D2D1_SIZE_U   GetWindowSize() const     = 0;
    virtual D2D1_POINT_2L GetWindowPosition() const = 0;
    virtual std::wstring  GetWindowTitle() const    = 0;

    virtual bool     IsMaximized() const     = 0;
    virtual bool     IsCaptionHidden() const = 0;
    virtual bool     HasBackdrop() const     = 0;
    virtual uint32_t GetDpi() const          = 0;

    virtual void Notify(IWindow_NotifyMessage message, WPARAM _, LPARAM data) = 0;
};
} // namespace Direct2D_UI

#include "components/window.h"

namespace Direct2D_UI {
struct MouseStatus {
    enum class Types : unsigned char {
        Left = 0,
        Right,
        Middle
    };

    D2D1_POINT_2L position       = {0, 0};
    Types         mouse_type     = Types::Left;
    bool          is_up          = false;
    bool          is_down        = false;
    bool          is_doubleclick = false;
    bool          is_move        = false;
    bool          is_nonclient   = false;
    char          hittest_result = HTNOWHERE;
    D2D1_POINT_2L delta_drag     = {0, 0};
};

inline Components::MouseStatus TranslateMouseStatus(
    const MouseStatus& status
) {
    // Magic.
    return *(const Components::MouseStatus*)(const void*)&status;
}

class BaseWindow : public IWindow {
  public:
    inline static std::wstring WindowClassName = L"Direct2D_window";

  private:
    inline static HINSTANCE                             _Instance = nullptr;
    inline static std::unordered_map<HWND, BaseWindow*> _InstanceMap{};

  public:
    BaseWindow() : _windowMinSize({400, 200}), _componentRoot(this) {}
    ~BaseWindow() override {
        if (!_InstanceMap.empty()) {
            return;
        }

        UnregisterClassW(WindowClassName.c_str(), _Instance);
    }

    uint32_t      GetDpi() const override { return _currentDpi; }
    HWND          GetWindow() const override { return _window; }
    D2D1_SIZE_U   GetWindowSize() const override { return _windowSize; }
    D2D1_POINT_2L GetWindowPosition() const override { return _windowPosition; }
    std::wstring  GetWindowTitle() const override { return _windowTitle; }

    bool IsMaximized() const override { return _isWindowMaximized; }
    bool IsHiddingInTaskbar() const { return _isHidingInTaskbar; }
    bool IsCaptionHidden() const override { return _isCaptionHidden; }
    bool IsMovable() const { return _isMovable; }
    bool IsSizeable() const { return _isSizeable; }
    bool HasBackdrop() const override { return _hasBackdrop; }

    auto& GetTimerScheduler() { return _timeScheduler; }
    auto& GetRenderableWindow() { return _componentRoot; }

    bool SetWindowSize(
        D2D1_SIZE_U size
    ) {
        if (_window) {
            if (SetWindowPos(_window, nullptr, 0, 0, size.width, size.height, SWP_NOMOVE | SWP_NOZORDER)) {
                _windowSize = size;
                _componentRoot.SetComponentSize({.width = PixelsToDips((float)size.width), .height = PixelsToDips((float)size.height)});
                return true;
            }

            return false;
        }

        _windowSize = size;
        return true;
    }
    void SetWindowMinimumSize(
        const D2D1_SIZE_U& size
    ) {
        _windowMinSize = size;
        SetWindowSize({.width = (std::max)(GetWindowSize().width, size.width), .height = (std::max)(GetWindowSize().height, size.height)});
    };
    bool SetWindowPosition(
        D2D_POINT_2L position
    ) {
        if (_window) {
            if (SetWindowPos(_window, nullptr, position.x, position.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER)) {
                _windowPosition = position;
                return true;
            }

            return false;
        }

        _windowPosition = position;
        return true;
    }

    bool SetWindowTitle(
        const std::wstring& title
    ) {
        if (_window) {
            return SetWindowTextW(_window, title.c_str());
        }

        _windowTitle = title;
        Invalidate();
        return true;
    }

    void SetWindowMovableByMouse(
        const bool& movable
    ) {
        _isMovable = movable;
    }

    bool ApplyAcrylic(
        const bool& enabled
    ) {
        // Comment: 使用 .5f 的alpha通道是为了呈现窗口背景的内容
        auto color = Components::Window::GetBackgroundColor();
        color.a    = .8f;

        const auto success = Win32Utils::SetWindowAcrylic(GetWindow(), enabled, color);
        _hasBackdrop       = success && enabled;
        return success;
    }

    void HideInTaskbar(
        const bool& hidden
    ) {
        _isHidingInTaskbar = hidden;
        if (GetWindow()) {
            auto style = GetWindowLongW(GetWindow(), GWL_EXSTYLE);

            if (hidden) {
                style |= WS_EX_TOOLWINDOW;
            } else {
                style &= ~WS_EX_TOOLWINDOW;
            }

            SetWindowLongW(GetWindow(), GWL_EXSTYLE, style);
        }
    }
    void HideCaption(
        const bool& hidden
    ) {
        _isCaptionHidden = hidden;
        Invalidate();
    }
    void FixSize(
        const bool& fixed
    ) {
        _isSizeable = !fixed;
        if (GetWindow()) {
            auto style = GetWindowLongW(GetWindow(), GWL_STYLE);

            if (_isSizeable) {
                style &= ~WS_SIZEBOX;
            } else {
                style |= WS_SIZEBOX;
            }

            SetWindowLongW(GetWindow(), GWL_STYLE, style);
        }
    }

    auto& GetMousePosition() const { return _mouse.position; }

    void Initialize(
        HINSTANCE instance, std::wstring title = L"Untitled Window 1", D2D1_POINT_2L position = {0, 0}, D2D1_SIZE_U size = {800, 600}
    ) {
#ifdef _DEBUG
        if (size.width < _windowMinSize.width || size.height < _windowMinSize.height) {
            // To developer:
            // 跳到此处语句说明你的窗口设定的太小了
            abort();
        }
#endif // _DEBUG

        _windowTitle    = title;
        _windowPosition = position;
        _windowSize     = size;

        static ATOM classAtom = NULL;
        if (classAtom != NULL) {
            return;
        }

        _Instance = instance;

        WNDCLASSEXW classInfo{};
        classInfo.cbSize        = sizeof WNDCLASSEXW;
        classInfo.cbClsExtra    = 0;
        classInfo.cbWndExtra    = 0;
        classInfo.style         = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
        classInfo.hInstance     = instance;
        classInfo.lpszMenuName  = L"";
        classInfo.lpszClassName = WindowClassName.c_str();
        classInfo.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        classInfo.lpfnWndProc   = BaseWindow::MainMessageProcedure;
        classInfo.hIcon         = nullptr;
        classInfo.hIconSm       = nullptr;
        classInfo.hCursor       = LoadCursor(nullptr, IDC_ARROW);

        classAtom = RegisterClassExW(&classInfo);
    }

    void Create() {
        uint32_t exstyle = WS_EX_NOREDIRECTIONBITMAP;
        if (IsHiddingInTaskbar()) {
            exstyle |= WS_EX_TOOLWINDOW;
        } else {
            exstyle |= WS_EX_APPWINDOW;
        }

        uint32_t style = WS_OVERLAPPEDWINDOW & ~WS_SYSMENU;
        if (!IsSizeable()) {
            style = style & ~WS_SIZEBOX;
        }

        _window = CreateWindowExW(
            exstyle,
            WindowClassName.c_str(),
            GetWindowTitle().c_str(),
            style,
            GetWindowPosition().x,
            GetWindowPosition().y,
            GetWindowSize().width,
            GetWindowSize().height,
            nullptr,
            nullptr,
            _Instance,
            (void*)this
        );
    }

    void Notify(
        IWindow_NotifyMessage message, WPARAM _, LPARAM data
    ) override {
        if (message == IWindow_NotifyMessage::InvalidateRectangle) {
            if (data) {
                return Invalidate(*(D2D1_RECT_F*)data);
            }

            Invalidate();
        }
    }

    bool CenterWindow() {
        MONITORINFO monitorInfo{.cbSize = sizeof MONITORINFO};
        if (!GetMonitorInfoW(MonitorFromWindow(GetWindow(), MONITOR_DEFAULTTONEAREST), &monitorInfo)) {
            return false;
        }

        return SetWindowPosition(
            {.x = monitorInfo.rcWork.left + (monitorInfo.rcWork.right - monitorInfo.rcWork.left - (int32_t)GetWindowSize().width) / 2,
             .y = monitorInfo.rcWork.top + (monitorInfo.rcWork.bottom - monitorInfo.rcWork.top - (int32_t)GetWindowSize().height) / 2}
        );
    }

  public:
    virtual void OnWindowCreated() noexcept = 0;

    virtual void InitializeComponents() noexcept = 0;

  private:
    void UpdateWindowDpi(
        uint32_t dpi
    ) {
        _currentDpi = dpi;
    }

    // Comment: 组件几何以 DIP 为单位，窗口与 D3D 表面以像素为单位，仅在边界换算。
    float_t PixelsToDips(
        float_t pixels
    ) const {
        return pixels * 96.f / (float_t)_currentDpi;
    }

    float_t DipsToPixels(
        float_t dips
    ) const {
        return dips * (float_t)_currentDpi / 96.f;
    }

    void SwitchRenderMode(
        bool isImmediate
    ) {
        _isImmediatelyRender = isImmediate;
        if (isImmediate) {
            _timeScheduler.RetireTask(L"Render Timer");

            ::InvalidateRect(_window, nullptr, FALSE);
            ::UpdateWindow(_window);
            return;
        }

        _timeScheduler.AssignIntervalTask(L"Render Timer", [this]() { Render(); }, 16);
    }

    void Invalidate(
        D2D1_RECT_F invalidRect = {}
    ) {
        if (Direct2D::IsEmpty(invalidRect)) {
            invalidRect.right  = PixelsToDips((float_t)GetWindowSize().width);
            invalidRect.bottom = PixelsToDips((float_t)GetWindowSize().height);
        }

        Direct2D::UnionRectF(_dirtyRect, invalidRect);

        _isDirty = true;
        if (_isImmediatelyRender) {
            Render();
            return;
        }
    }

    void Render() {
        HRESULT result = S_OK;
        if (_isDirty) {
            result = _visualContext.BeginDraw(
                Direct2D::RectFToL({
                    .left   = DipsToPixels(_dirtyRect.left),
                    .top    = DipsToPixels(_dirtyRect.top),
                    .right  = DipsToPixels(_dirtyRect.right),
                    .bottom = DipsToPixels(_dirtyRect.bottom),
                })
            );
        } else {
            result = _visualContext.BeginDraw();
        }
        _dirtyRect = {};
        _isDirty   = false;

        if (FAILED(result)) {
            // What the hell?!
            return;
        }
        auto& graphics = _visualContext.GetGraphics();
        graphics.Clear();

        Components::ComponentRenderEvent event{Components::EventTypes::Render};
        event.dpi      = _currentDpi;
        event.graphics = &graphics;
        _componentRoot.MessageProcedure(&event);

        graphics.SetTransform(D2D1::Matrix3x2F::Identity());

        result = _visualContext.EndDraw();
        _visualContext.Commit();

        if (FAILED(result) || result == D2DERR_RECREATE_TARGET) {
            _visualContext.DetachWindow();
            _visualContext.AttachWindow(_window);

            Components::ComponentReloadResourceEvent event_{Components::EventTypes::ReloadResource};
            event_.graphics = &graphics;
            _componentRoot.MessageProcedure(&event_);
        }
    }

    bool NativeHitTest(
        _In_ const POINT& position, _Inout_ LRESULT& result
    ) const {
        const auto borderX = GetSystemMetricsForDpi(SM_CXSIZEFRAME, _currentDpi);
        const auto borderY = GetSystemMetricsForDpi(SM_CYSIZEFRAME, _currentDpi);

        if (!IsMaximized() && (position.x <= borderX || position.x >= (int)GetWindowSize().width - borderX)) {
            return false;
        }

        if (!IsMaximized() && position.y <= borderY) {
            result = HTTOP;
            return true;
        }

        if (const auto captionHight = Window::ConstScale::WINDOW_CONTROL_PANEL_BUTTON_HEIGHT / 96.0 * _currentDpi; position.y <= captionHight) {
            if (IsCaptionHidden()) {
                result = HTCLIENT;
                return true;
            }

            const auto buttonWidth = Window::ConstScale::WINDOW_CONTROL_PANEL_BUTTON_WIDTH / 96.0 * _currentDpi;
            const auto relatedLeft = GetWindowSize().width - 3 * buttonWidth;
            if (relatedLeft + 2 * buttonWidth <= position.x) {
                result = HTCLOSE;
                return true;
            }

            if (relatedLeft + 1 * buttonWidth <= position.x) {
                result = HTMAXBUTTON;
                return true;
            }

            if (relatedLeft + 0 * buttonWidth <= position.x) {
                result = HTMINBUTTON;
                return true;
            }

            if (!IsMovable()) {
                return false;
            }

            result = HTCAPTION;
            return true;
        }

        return false;
    }

    // -- Message Procedure

    bool CALLBACK HitTestMessageProcedure(
        UINT message, WPARAM, LPARAM lParam, _Out_ LRESULT& result
    ) {
        result = NULL;

        if (message != WM_NCHITTEST) {
            return false;
        }

        POINT mousePosition{(int32_t)(int16_t)LOWORD(lParam), (int32_t)(int16_t)HIWORD(lParam)};
        ScreenToClient(_window, &mousePosition);

        return NativeHitTest(mousePosition, result);
    }

    bool CALLBACK MouseMessageProcedure(
        UINT message, WPARAM wParam, LPARAM lParam, _Out_ LRESULT& result
    ) {
        result = NULL;

        static bool isTracked = false;

        const auto isMouseLeaveMessage = message == WM_NCMOUSELEAVE || message == WM_MOUSELEAVE;

        if (isMouseLeaveMessage) {
            isTracked = false;

            // Comment: 客户区 <-> 非客户区 切换也会发离开消息，此时鼠标还在窗口里，不能清状态；
            // 只把跟踪挪到鼠标现在所在的另一边，状态交给随后的移动消息更新。
            POINT cursor{};
            GetCursorPos(&cursor);
            if (WindowFromPoint(cursor) == _window) {
                TRACKMOUSEEVENT trackEvent{.cbSize = sizeof TRACKMOUSEEVENT, .dwFlags = TME_LEAVE, .hwndTrack = _window};
                if (message == WM_MOUSELEAVE) {
                    trackEvent.dwFlags |= TME_NONCLIENT;
                }

                isTracked = TrackMouseEvent(&trackEvent) != FALSE;
                return true;
            }

            _mouse = MouseStatus{};

            PRINT_MOUSE_EVENT(&_mouse);
            Components::ComponentMouseEvent event{Components::EventTypes::Mouse};
            event.status = TranslateMouseStatus(_mouse);
            _componentRoot.MessageProcedure(&event);
            return true;
        };

        const bool isNCMouseMessage     = message >= WM_NCMOUSEMOVE && message <= WM_NCMBUTTONDBLCLK;
        const bool isClientMouseMessage = message >= WM_MOUSEFIRST && message <= WM_MBUTTONDBLCLK;
        const bool isMouseMoveMessage   = message == WM_MOUSEMOVE || message == WM_NCMOUSEMOVE;

        if (!isNCMouseMessage && !isClientMouseMessage) {
            return false;
        }

        const auto previousPosition = _mouse.position;

        _mouse.position = {(int32_t)(int16_t)LOWORD(lParam), (int32_t)(int16_t)HIWORD(lParam)};
        if (isNCMouseMessage) {
            ScreenToClient(_window, &_mouse.position);
        }

        if (_mouse.is_down) {
            _mouse.delta_drag = {.x = _mouse.position.x - previousPosition.x, .y = _mouse.position.y - previousPosition.y};
        } else {
            _mouse.delta_drag = {0, 0};
        }

        _mouse.hittest_result = HTCLIENT;
        LRESULT hitTest{};
        if (NativeHitTest(_mouse.position, hitTest)) {
            _mouse.hittest_result = (char)hitTest;
        }

        _mouse.is_move      = isMouseMoveMessage;
        _mouse.is_nonclient = isNCMouseMessage;

        if (_mouse.is_move) {
            _mouse.is_up          = false;
            _mouse.is_doubleclick = false;

            if (!isTracked) {
                isTracked = true;

                TRACKMOUSEEVENT trackEvent{.cbSize = sizeof TRACKMOUSEEVENT, .dwFlags = TME_LEAVE, .hwndTrack = _window};
                if (_mouse.is_nonclient) {
                    trackEvent.dwFlags |= TME_NONCLIENT;
                }

                TrackMouseEvent(&trackEvent);
            }

            PRINT_MOUSE_EVENT(&_mouse);
            Components::ComponentMouseEvent event{Components::EventTypes::Mouse};
            event.status = TranslateMouseStatus(_mouse);
            _componentRoot.MessageProcedure(&event);
            return true;
        }

        const auto index  = isNCMouseMessage ? (message - WM_NCMOUSEMOVE) : (message - WM_MOUSEMOVE);
        const auto action = (index - 1) % 3;

        _mouse.mouse_type     = (MouseStatus::Types)((index - 1) / 3);
        _mouse.is_down        = (action == 0);
        _mouse.is_up          = (action == 1);
        _mouse.is_doubleclick = (action == 2);

        if (_mouse.is_up) {
            _mouse.delta_drag = {0, 0};
        }

        if (message == WM_NCLBUTTONUP) {
            if (wParam == HTREDUCE) ShowWindow(_window, SW_MINIMIZE);
            if (wParam == HTZOOM) ShowWindow(_window, _isWindowMaximized ? SW_RESTORE : SW_MAXIMIZE);
            if (wParam == HTCLOSE) DestroyWindow(_window);

            if (wParam != HTCLOSE) {
                // Comment: Position needs to be re-calculated as the window rectangle has been changed.
                _mouse.position = {(int32_t)(int16_t)LOWORD(lParam), (int32_t)(int16_t)HIWORD(lParam)};
                ScreenToClient(_window, &_mouse.position);

                LRESULT reHitTest{};
                _mouse.hittest_result = HTCLIENT;
                if (NativeHitTest(_mouse.position, reHitTest)) {
                    _mouse.hittest_result = (char)reHitTest;
                }
            }
        }

        PRINT_MOUSE_EVENT(&_mouse);
        Components::ComponentMouseEvent event{Components::EventTypes::Mouse};
        event.status = TranslateMouseStatus(_mouse);
        _componentRoot.MessageProcedure(&event);

        if (message == WM_NCLBUTTONDOWN || message == WM_NCLBUTTONUP) {
            return wParam == HTREDUCE || wParam == HTZOOM || wParam == HTCLOSE;
        }

        // Comment: Preserve that system processes HTCAPTION hit test result.
        if (isNCMouseMessage) {
            return false;
        }

        return true;
    }

    bool CALLBACK MessageProcedure(
        UINT message, WPARAM wParam, LPARAM lParam, _Out_ LRESULT& result
    ) {
        result = NULL;

        if (message == WM_CREATE) {
            UpdateWindowDpi(GetDpiForWindow(_window));
            Direct2D::Resource::ResourceManager::GetInstance().UpdateResources();

            _timeScheduler.AttachWindow(_window);
            SwitchRenderMode(true);

            _visualContext.AttachWindow(_window);
            InitializeComponents();

            Components::ComponentReloadResourceEvent event{Components::EventTypes::ReloadResource};
            event.graphics = &_visualContext.GetGraphics();
            _componentRoot.MessageProcedure(&event);

            OnWindowCreated();
            return true;
        }

        if (message == WM_DESTROY) {
            _timeScheduler.Clear();
            _visualContext.DetachWindow();
            return false;
        }

        if (message == WM_SETTEXT) {
            _windowTitle = (const wchar_t*)lParam;
            Invalidate();
            return false;
        }

        if (message == WM_GETMINMAXINFO && !Direct2D::IsEmpty(_windowMinSize)) {
            auto* info             = (MINMAXINFO*)lParam;
            info->ptMinTrackSize.x = _windowMinSize.width;
            info->ptMinTrackSize.y = _windowMinSize.height;
            return true;
        }

        if (message == WM_SIZE) {
            auto size   = D2D1::SizeU(LOWORD(lParam), HIWORD(lParam));
            _windowSize = size;

            _componentRoot.SetComponentSize({.width = PixelsToDips((float)size.width), .height = PixelsToDips((float)size.height)});
            _isWindowMaximized = wParam == SIZE_MAXIMIZED;

            _visualContext.CreateSurface(_windowSize);
            _dirtyRect = {};
            Invalidate();

            if (_isImmediatelyRender) {
                _visualContext.Commit();
            }
            return true;
        }

        if (message == WM_MOVE) {
            _windowPosition = {(int32_t)(int16_t)LOWORD(lParam), (int32_t)(int16_t)HIWORD(lParam)};
            return true;
        }

        if (message == WM_DPICHANGED) {
            _currentDpi = HIWORD(wParam);

            const auto* suggested = (RECT*)lParam;
            SetWindowPos(_window, nullptr, suggested->left, suggested->top, suggested->right - suggested->left, suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);

            _visualContext.CreateSurface(_windowSize);
            _dirtyRect = {};
            Invalidate();
            return true;
        }

        if (message == WM_SETTINGCHANGE && lParam != NULL && wcscmp((LPCWSTR)lParam, L"ImmersiveColorSet") == 0) {
            ThemeManager::GetSingleton().SynchronizeThemeFromSystem();
            Invalidate();
        }

        if (message == WM_PAINT) {
            if (_isImmediatelyRender) {
                Render();
            }

            ValidateRect(_window, nullptr);
            return true;
        }

        if (message == WM_TIMER && _timeScheduler.TimerMessageProcedure(wParam)) {
            return true;
        }

        if (HitTestMessageProcedure(message, wParam, lParam, result)) {
            return true;
        }

        if (MouseMessageProcedure(message, wParam, lParam, result)) {
            return true;
        }

        return false;
    }

    static bool CALLBACK WindowMarginProcedure(
        HWND window, UINT message, WPARAM wParam, LPARAM lParam, _Out_ LRESULT& result
    ) {
        result = NULL;

        if (message == WM_ACTIVATE) {
            MARGINS margins = {0};
            DwmExtendFrameIntoClientArea(window, &margins);
            result = TRUE;
            return true;
        }

        if (message != WM_NCCALCSIZE) {
            return false;
        }

        const auto dpi       = GetDpiForWindow(window);
        const int  edgeWidth = GetSystemMetricsForDpi(SM_CXSIZEFRAME, dpi);
        const int  edgeHight = GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi);

        if (wParam) {
            auto* param = (NCCALCSIZE_PARAMS*)lParam;

            if (IsZoomed(window)) {
                MONITORINFO monitorInfo{.cbSize = sizeof MONITORINFO};
                if (GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitorInfo)) {
                    param->rgrc[0] = monitorInfo.rcWork;
                    return true;
                }

                const auto border      = edgeWidth + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
                param->rgrc[0].left   += border;
                param->rgrc[0].top    += border;
                param->rgrc[0].right  -= border;
                param->rgrc[0].bottom -= border;
                return true;
            }

            param->rgrc[0].top    += 0;
            param->rgrc[0].left   += edgeWidth;
            param->rgrc[0].right  -= edgeWidth;
            param->rgrc[0].bottom -= edgeHight;
            return true;
        }

        auto* clientRect    = (RECT*)lParam;
        clientRect->top    += 0;
        clientRect->left   += edgeWidth;
        clientRect->right  -= edgeWidth;
        clientRect->bottom -= edgeHight;
        return true;
    }

    static LRESULT CALLBACK MainMessageProcedure(
        HWND window, UINT message, WPARAM wParam, LPARAM lParam
    ) {
        BaseWindow* instance = nullptr;
        {
            auto result = _InstanceMap.find(window);
            if (result != _InstanceMap.end()) {
                instance = result->second;
            }
        }

        if (message == WM_CREATE) {
            const auto* createStruct = (CREATESTRUCTW*)lParam;
            instance                 = (BaseWindow*)createStruct->lpCreateParams;

            if (instance) {
                instance->_window    = window;
                _InstanceMap[window] = instance;
            }
        }

        if (message == WM_ERASEBKGND) {
            return NULL;
        }

        LRESULT procedureResult = NULL;
        if (WindowMarginProcedure(window, message, wParam, lParam, procedureResult)) {
            return procedureResult;
        }

        if (instance == nullptr) {
            return DefWindowProcW(window, message, wParam, lParam);
        }

        if (instance->MessageProcedure(message, wParam, lParam, procedureResult)) {
            return procedureResult;
        }

        if (message == WM_DESTROY) {
            _InstanceMap.erase(window);

            if (_InstanceMap.empty()) {
                PostQuitMessage(NULL);
            }

            return NULL;
        }

        return DefWindowProcW(window, message, wParam, lParam);
    }

  private:
    HWND                  _window        = nullptr;
    Utils::TimerScheduler _timeScheduler = {};

    // --- Properties ---

    bool _isImmediatelyRender = true;
    bool _isHidingInTaskbar   = false;
    bool _isCaptionHidden     = false;
    bool _isMovable           = true;
    bool _isSizeable          = true; // Comment: 这翻译对吗
    bool _hasBackdrop         = false;

    // --- Statuses ---

    bool        _isDirty   = false;
    D2D1_RECT_F _dirtyRect = {};

    uint32_t      _currentDpi        = 96;
    bool          _isWindowMaximized = false;
    std::wstring  _windowTitle       = {};
    D2D1_SIZE_U   _windowSize        = {};
    D2D1_SIZE_U   _windowMinSize     = {};
    D2D1_POINT_2L _windowPosition    = {};

    Direct2D::VisualContext _visualContext;
    Components::Window      _componentRoot;

  private:
    MouseStatus _mouse;
};

_Success_(
    return == S_OK
) inline HRESULT Initialize() {
    const auto result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    Direct2D_UI::Direct2D::Resource::ResourceManager::GetInstance();

    return result;
}

inline void Uninitialize() {
    CoUninitialize();
}

inline auto DoMessageLoop() {
    MSG msg;

    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return (int)msg.wParam;
}
} // namespace Direct2D_UI
