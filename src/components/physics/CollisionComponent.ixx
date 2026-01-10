export module StarSurvivor.Components.CollisionComponent;

import <string>;
import <functional>;
import Utils;

import Framework;
import Framework.Scene;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.CameraComponent;

export class CollisionComponent : public ECS::Component {
public:
    constexpr std::string GetName() const { return "Collision"; }

    enum class ShapeType { Rectangle, Circle, Polygon };

    bool CheckCollision(const CollisionComponent& other) const;
    RectF GetWorldRect() const {
        if (!transform) return RectF(offset.x, offset.y, offset.x + size.width, offset.y + size.height);
        PointF pos = transform->position;
        return RectF(pos.x + offset.x, pos.y + offset.y, pos.x + offset.x + size.width, pos.y + offset.y + size.height);
    }
    
    RectF GetScreenRect(const CameraComponent* camera) const {
        if (!transform || !camera) return GetWorldRect();
        PointF screenPos = camera->WorldToScreen(transform->position);
        return RectF(screenPos.x + offset.x, screenPos.y + offset.y, screenPos.x + offset.x + size.width, screenPos.y + offset.y + size.height);
    }
    bool IsTrigger() const { return isTrigger; }
    void SetTrigger(bool trigger) { isTrigger = trigger; }

    ShapeType shapeType = ShapeType::Rectangle;
    PointF offset = {0,0};
    SizeF size = {50,50};
    float radius = 25.0f;
    bool isTrigger = false;

    std::function<void(ECS::EntityID)> onCollisionEnter;
    std::function<void(ECS::EntityID)> onCollisionStay;
    std::function<void(ECS::EntityID)> onCollisionExit;

    TransformComponent* transform = nullptr;
};
