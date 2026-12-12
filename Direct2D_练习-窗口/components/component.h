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
/// <summary>
/// It stores the relative rectangle data of component.
/// </summary>
struct Rectangle {
    float left   = 0;
    float top    = 0;
    float right  = 0;
    float bottom = 0;
    float width  = 0;
    float height = 0;

    D2D1_SIZE_F GetSize() const { return {width, height}; }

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
    ReloadResource,
    Mouse
};

struct ComponentEvent {
    EventTypes type;
};

struct ComponentRenderEvent : public ComponentEvent {
    EventTypes          type     = EventTypes::Render;
    uint32_t            dpi      = 0;
    Direct2D::Graphics* graphics = nullptr;
};

struct ComponentReloadResourceEvent : public ComponentEvent {
    EventTypes          type     = EventTypes::ReloadResource;
    Direct2D::Graphics* graphics = nullptr;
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

    // --- Component tree operation.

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
        Invalidate();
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
        Invalidate();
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

    // --- Each component logic.

  public:
    // Comment: 组件的左上角是渲染原点，里面的渲染就不用带入 GetPosition 的值了。
    virtual bool Render(Direct2D::Graphics&, const uint32_t& dpi) = 0;

    virtual void OnCreate(Direct2D::Graphics& graphics) = 0;
    virtual void OnDiscard()                            = 0;

    void ReloadResource(
        _In_ Direct2D::Graphics& source
    ) {
        OnDiscard();
        OnCreate(source);

        for (const auto& child : _children) {
            child->ReloadResource(source);
        }
    }

    D2D1_POINT_2F TransformOriginToLeftTop() const {
        D2D1_SIZE_F size = {0, 0};
        if (GetParent()) {
            size = GetParent()->GetComponentSize();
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

    Definition::Rectangle GetComponentRectangle() const { return _rectangle; }
    virtual D2D1_POINT_2F GetComponentAbsolutePosition() {
        const auto    origin         = TransformOriginToLeftTop();
        D2D1_POINT_2F parentPosition = {0.f};
        if (GetParent()) {
            parentPosition = GetParent()->GetComponentAbsolutePosition();
        }

        return {.x = parentPosition.x + origin.x, .y = parentPosition.y + origin.y};
    };
    virtual D2D1_SIZE_F GetComponentSize() const { return {.width = _rectangle.width, .height = _rectangle.height}; };

    virtual void SetComponentRelativePosition(
        const D2D1_RECT_F& position
    ) {
        _rectangle.SetPosition(position);
        Invalidate();
    };
    virtual void SetComponentSize(
        const D2D1_SIZE_F& size
    ) {
        _rectangle.SetSize(size);
        Invalidate();
    };

    virtual void Invalidate() { Invalidate(Direct2D::PointAndSizeFToRectF(GetComponentAbsolutePosition(), GetComponentSize())); }
    virtual void Invalidate(
        const D2D1_RECT_F& rect
    ) {
        _dirtyRect = Direct2D::UnionRectF(_dirtyRect, rect);
        _isDirty   = true;
        if (_parent != nullptr) {
            _parent->Invalidate(rect);
        }

        // Then, window component will override this function to notify the real window.
    }

    Component* HitTest(
        D2D1_POINT_2L position
    ) {}

    Definition::Rectangle _rectangle;

  private:
    bool        _isDirty;
    D2D1_RECT_F _dirtyRect;

    // --- Event operation.

    void PreRender(
        ComponentRenderEvent* event
    ) {
        if (event == nullptr) {
            return;
        }

        auto& graphics = *event->graphics;

        // Comment: 组件几何一律以 DIP 为单位，dpi 缩放由渲染目标的 SetDpi 完成，这里不再乘比例。
        const auto parentMatrix = graphics.GetTransform();
        const auto position     = GetComponentAbsolutePosition();
        const auto size         = GetComponentSize();
        const auto local        = D2D1::Matrix3x2F::Translation(position.x, position.y);
        graphics.SetTransform(parentMatrix * local);
        graphics.PushAxisAlignedClip(D2D1::RectF(0.f, 0.f, size.width, size.height));

        Render(graphics, event->dpi);

        if (_isDirty) {
            _isDirty   = false;
            _dirtyRect = {};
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

        if (const auto* _ = (const ComponentReloadResourceEvent*)event; event->type == EventTypes::ReloadResource) {
            // 这里被 Window 组件阻断，不应该在其他组件处理这个事件。
        }

        if (const auto* _ = (ComponentMouseEvent*)event; event->type == EventTypes::Mouse) {
            // 这里被 Window 组件阻断，不应该在其他组件处理这个事件。
            return;
        }
    }
};
} // namespace Direct2D_UI::Components