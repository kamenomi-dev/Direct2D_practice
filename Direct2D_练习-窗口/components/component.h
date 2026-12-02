#pragma once
#include "../direct2d/render.h"

#include <list>
#include <memory>

#ifdef _DEBUG
#include <assert.h>
#endif // _DEBUG

namespace Direct2D_UI {
class BaseWindow;
}

namespace Direct2D_UI::Components {
class Window;
}

namespace Direct2D_UI::Components {
namespace Definition {
// 位置坐标是相对的
struct Rectangle {
    float left   = 0;
    float top    = 0;
    float right  = 0;
    float bottom = 0;
    float width  = 0;
    float height = 0;

    void SetPosition(
        const D2D1_RECT_F& position
    ) {
        top    = position.top;
        left   = position.left;
        right  = position.right;
        bottom = position.bottom;
    }

    void SetSize(
        const D2D1_SIZE_F& size
    ) {
        width  = size.width;
        height = size.height;
    }

    D2D1_SIZE_F GetSize() { return {width, height}; }
};
}; // namespace Definition

struct MouseStatus {
    enum class Types : unsigned char {
        Left = 0,
        Right,
        Middle
    };

    D2D1_POINT_2L position = {0, 0};
    Types         mouse_type;
    bool          is_up          = false;
    bool          is_down        = false;
    bool          is_doubleclick = false;
    bool          is_move        = false;
    bool          is_nonclient   = false;
    char          hittest_result = HTNOWHERE;
    D2D1_POINT_2L delta_drag;
};

enum class EventTypes : uint16_t {
    Render,
    RenderTargetUpdated,
    Mouse
};

struct ComponentEvent {
    EventTypes type;
};

struct ComponentRenderEvent : public ComponentEvent {
    EventTypes          type     = EventTypes::Render;
    Direct2D::Graphics* graphics = nullptr;
};

struct ComponentRenderTargetUpdatedEvent : public ComponentEvent {
    EventTypes          type        = EventTypes::RenderTargetUpdated;
    Direct2D::Graphics* newGraphics = nullptr;
};

struct ComponentMouseEvent : ComponentEvent {
    EventTypes  type   = EventTypes::Mouse;
    MouseStatus status = {};
}; // namespace Direct2D_UI::Components

class Component {
    using ComponentPtr = std::shared_ptr<Component>;

  public:
    Component(const Component&) = delete;
    Component(Component&&)      = delete;
    Component()                 = default;
    virtual ~Component()        = default;

    // Node operation

    auto* GetParent() const { return _parent; }
    auto& GetChildren() const { return _children; }

    void AppendChild(
        const ComponentPtr& child
    ) {
        InsertChildBefore(child, nullptr);
    }

    void PrependChild(
        const ComponentPtr& child
    ) {
        InsertChildBefore(child, _children.empty() ? nullptr : _children.front().get());
    }

    void InsertChildBefore(
        const ComponentPtr& child, _In_ const Component* reference
    ) {
        if (!child || child.get() == this || child->_parent != nullptr) {
            return;
        }

        auto position = _children.end();
        if (reference != nullptr) {
            position = FindChild(reference);
            if (position == _children.end()) {
                return;
            }
        }

        child->_parent = this;
        _children.insert(position, child);
        InvalidateSelf();
    }

    _Success_(return == true);
    bool RemoveChild(
        const Component* child
    ) {
        const auto position = FindChild(child);
        if (position == _children.end()) {
            return false;
        }

        (*position)->_parent = nullptr;
        _children.erase(position);
        InvalidateSelf();
        return true;
    }

    void RemoveFromParent() {
        if (_parent != nullptr) {
            _parent->RemoveChild(this);
        }
    }

  private:
    using ChildIterator = std::list<ComponentPtr>::iterator;

    ChildIterator FindChild(
        const Component* child
    ) {
        return std::find_if(_children.begin(), _children.end(), [child](const ComponentPtr& item) { return item.get() == child; });
    }

  private:
    Component*              _parent;
    std::list<ComponentPtr> _children;

  public:
    // Comment: 组件的左上角是渲染原点，里面的渲染就不用带入 GetPosition 的值了。
    virtual bool Render(Direct2D::Graphics&) = 0;

    virtual void OnCreate(Direct2D::Graphics& graphics) = 0;
    virtual void OnDiscard()                            = 0;

    D2D1_POINT_2F TransformOriginToLeftTop() const {
        D2D1_SIZE_F size = {0, 0};
        if (GetParent()) {
            size = GetParent()->GetSize();
        }

        auto top  = _rectangle.top;
        auto left = _rectangle.left;

        if (top == FLT_MAX) {
            top = size.height - _rectangle.height - _rectangle.bottom;
        }

        if (left == FLT_MAX) {
            left = size.width - _rectangle.width - _rectangle.right;
        }

        return {.x = left, .y = top};
    }

    virtual D2D1_POINT_2F GetAbsolutePosition() {
        const auto    origin         = TransformOriginToLeftTop();
        D2D1_POINT_2F parentPosition = {0.f};
        if (GetParent()) {
            parentPosition = GetParent()->GetAbsolutePosition();
        }

        return {.x = parentPosition.x + origin.x, .y = parentPosition.y + origin.y};
    };

    virtual D2D1_SIZE_F GetSize() const { return {.width = _rectangle.width, .height = _rectangle.height}; };

    virtual void SetRelativePosition(
        const D2D1_RECT_F& position
    ) {
        _rectangle.SetPosition(position);
        InvalidateSelf();
    };

    virtual void SetSize(
        const D2D1_SIZE_F& size
    ) {
        _rectangle.SetSize(size);
        InvalidateSelf();
    };

    virtual void Invalidate(
        const D2D1_RECT_F& rect
    ) {
        if (_hasDirtyRect) {
            _dirtyRect.left   = (std::min)(_dirtyRect.left, rect.left);
            _dirtyRect.top    = (std::min)(_dirtyRect.top, rect.top);
            _dirtyRect.right  = (std::max)(_dirtyRect.right, rect.right);
            _dirtyRect.bottom = (std::max)(_dirtyRect.bottom, rect.bottom);
        } else {
            _dirtyRect    = rect;
            _hasDirtyRect = true;
        }

        _isDirty = true;
        if (_parent != nullptr) {
            _parent->Invalidate(rect);
        }

        // Then, window component will override this function to notify the real window.
    }

    void InvalidateSelf() { Invalidate(Direct2D::PointAndSizeFToRectF(GetAbsolutePosition(), GetSize())); }

    virtual void UpdateRenderTarget(
        _In_ Direct2D::Graphics& source
    ) {
        OnDiscard();
        OnCreate(source);

        for (const auto& child : _children) {
            child->UpdateRenderTarget(source);
        }
    }

    Definition::Rectangle _rectangle;

  private:
    bool        _isDirty;
    bool        _hasDirtyRect;
    D2D1_RECT_F _dirtyRect;

    // Event operation

    void PreRender(
        ComponentRenderEvent* event
    ) {
        auto& graphics = *event->graphics;

#ifdef _DEBUG
        assert(event->graphics != nullptr);
#endif // _DEBUG

        const auto parentMatrix = graphics.GetTransform();
        const auto local        = D2D1::Matrix3x2F::Translation(GetAbsolutePosition().x, GetAbsolutePosition().y);
        graphics.SetTransform(parentMatrix * local);
        graphics.PushAxisAlignedClip(D2D1::RectF(0.f, 0.f, GetSize().width, GetSize().height));

        // log
        cos(0.f);

        Render(graphics);

        if (_isDirty) {
            _isDirty      = false;
            _hasDirtyRect = false;
            _dirtyRect    = {};
        }

        for (const auto& child : _children) {
            child->MessageProcedure(event);
        }

        graphics.PopAxisAlignedClip();
        graphics.SetTransform(parentMatrix);
    }

  public:
    virtual void MessageProcedure(
        _In_ ComponentEvent* event
    ) {
        if (event == nullptr) {
            return;
        }

        if (auto* renderEvent = (ComponentRenderEvent*)event; event->type == EventTypes::Render) {
            PreRender(renderEvent);
            return;
        }

        if (const auto* _ = (const ComponentRenderTargetUpdatedEvent*)event; event->type == EventTypes::RenderTargetUpdated) {
            // 这里被 Window 组件阻断，不应该在其他组件处理这个事件。
        }

        if (const auto* _ = (ComponentMouseEvent*)event; event->type == EventTypes::Mouse) {
            // 这里被 Window 组件阻断，不应该在其他组件处理这个事件。
            return;
        }
    }
};
} // namespace Direct2D_UI::Components