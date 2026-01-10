module;

#include "../../pch.h"

export module StarSurvivor.Components.CameraComponent;

import <string>;
import Utils;

import Framework;
import StarSurvivor.Components.TransformComponent;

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

    RectF viewport = {0,0,WINDOW_WIDTH,WINDOW_HEIGHT};
    float orthographicSize = 5.0f;
    float zoom = 1.0f;
    bool isMainCamera = false;

    TransformComponent* transform = nullptr;
private:
    bool dirty = true;
};
