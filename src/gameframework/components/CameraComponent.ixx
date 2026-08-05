module;


export module GameFramework.Components.CameraComponent;

import std;

import Utils;

import Framework;
import GameFramework.Screen;
import GameFramework.Components.TransformComponent;

export class CameraComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Camera"; }

    void SetViewport(float left, float top, float width, float height) {
        viewport = RectF(left, top, left + width, top + height);
        dirty = true;
    }

    void SetOrthographicSize(float size) { orthographicSize = size; dirty = true; }

    PointF WorldToScreen(const PointF& worldPos) const {
        if (!transform) return worldPos;
        PointF cameraPos = transform->position;
        return PointF((worldPos.x - cameraPos.x) * zoom + viewport.left + viewport.Width() / 2,
                            (worldPos.y - cameraPos.y) * zoom + viewport.top + viewport.Height() / 2);
    }

    PointF ScreenToWorld(const PointF& screenPos) const {
        if (!transform) return screenPos;
        PointF cameraPos = transform->position;
        return PointF((screenPos.x - viewport.left - viewport.Width() / 2) / zoom + cameraPos.x,
                            (screenPos.y - viewport.top - viewport.Height() / 2) / zoom + cameraPos.y);
    }

    bool IsInView(const RectF& bounds) const {
        RectF viewBounds = GetViewBounds();
        return !(bounds.right < viewBounds.left || bounds.left > viewBounds.right || bounds.bottom < viewBounds.top || bounds.top > viewBounds.bottom);
    }

    RectF GetViewBounds() const {
        if (!transform) return viewport;
        PointF cameraPos = transform->position;
        float width = viewport.Width() / zoom;
        float height = viewport.Height() / zoom;
        return RectF(cameraPos.x - width / 2, cameraPos.y - height / 2, cameraPos.x + width / 2, cameraPos.y + height / 2);
    }
    bool IsDirty() const { return dirty; }
    void ClearDirty() { dirty = false; }

    // 视口缺省取运行时屏幕尺寸（GameApplication 在创建场景前设置；Scene 创建相机时显式覆盖）
    RectF viewport = {0, 0, Screen::GetScreenSize().width, Screen::GetScreenSize().height};
    float orthographicSize = 5.0f;
    float zoom = 1.0f;
    bool isMainCamera = false;

    observer_ptr<TransformComponent> transform = nullptr;
private:
    bool dirty = true;
};
