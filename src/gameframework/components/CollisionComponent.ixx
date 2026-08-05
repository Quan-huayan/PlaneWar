export module GameFramework.Components.CollisionComponent;

import std;

import Utils;

import Framework;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.CameraComponent;

export class CollisionComponent : public ECS::Component {
public:
    constexpr std::string GetName() const { return "Collision"; }

    enum class ShapeType { Rectangle, Circle, Polygon };

    void Serialize(Json::JsonValue& out) const override {
        const char* shape = "Rectangle";
        if (shapeType == ShapeType::Circle) shape = "Circle";
        else if (shapeType == ShapeType::Polygon) shape = "Polygon";
        out.Set("shape", Json::JsonValue::MakeString(shape));
        out.Set("offsetX", Json::JsonValue::MakeNumber(offset.x));
        out.Set("offsetY", Json::JsonValue::MakeNumber(offset.y));
        out.Set("sizeWidth", Json::JsonValue::MakeNumber(size.width));
        out.Set("sizeHeight", Json::JsonValue::MakeNumber(size.height));
        out.Set("radius", Json::JsonValue::MakeNumber(radius));
        out.Set("isTrigger", Json::JsonValue::MakeBool(isTrigger));
    }
    void Deserialize(const Json::JsonValue& in) override {
        auto& shape = in.Get("shape");
        if (shape.IsString()) {
            auto name = shape.AsString();
            shapeType = name == "Circle" ? ShapeType::Circle
                       : name == "Polygon" ? ShapeType::Polygon
                       : ShapeType::Rectangle;
        }
        offset.x = (float)in.Get("offsetX").AsNumber();
        offset.y = (float)in.Get("offsetY").AsNumber();
        // 只设存在的键：Circle 类 Prefab 只有 radius（无 size 键），清零会让 AABB 退化导致碰撞失效
        if (in.Get("sizeWidth").IsNumber()) size.width = (float)in.Get("sizeWidth").AsNumber();
        if (in.Get("sizeHeight").IsNumber()) size.height = (float)in.Get("sizeHeight").AsNumber();
        radius = (float)in.Get("radius").AsNumber();
        isTrigger = in.Get("isTrigger").AsBool();
    }

    bool CheckCollision(const CollisionComponent& other) const;
    static bool CheckRectangleRectangleCollision(const CollisionComponent& rect1, const CollisionComponent& rect2);
    static bool CheckCircleCircleCollision(const CollisionComponent& circle1, const CollisionComponent& circle2);
    static bool CheckRectangleCircleCollision(const CollisionComponent& rect, const CollisionComponent& circle);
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
    
    // 点旋转函数
    PointF RotatePoint(const PointF& point, float angle) const {
        float cosAngle = std::cos(angle);
        float sinAngle = std::sin(angle);
        return PointF(
            point.x * cosAngle - point.y * sinAngle,
            point.x * sinAngle + point.y * cosAngle
        );
    }
    
    // 获取旋转后的边界框（OBB）
    std::vector<PointF> GetWorldOBB() const {
        std::vector<PointF> corners;
        if (!transform) {
            corners.push_back({offset.x, offset.y});
            corners.push_back({offset.x + size.width, offset.y});
            corners.push_back({offset.x + size.width, offset.y + size.height});
            corners.push_back({offset.x, offset.y + size.height});
            return corners;
        }
        
        PointF center = transform->position + offset + PointF(size.width * 0.5f, size.height * 0.5f);
        float angle = transform->rotation;
        
        // 计算相对于中心的四个角
        std::vector<PointF> localCorners = {
            {-size.width * 0.5f, -size.height * 0.5f},
            {size.width * 0.5f, -size.height * 0.5f},
            {size.width * 0.5f, size.height * 0.5f},
            {-size.width * 0.5f, size.height * 0.5f}
        };
        
        // 旋转并转换到世界坐标
        for (const auto& corner : localCorners) {
            PointF rotated = RotatePoint(corner, angle);
            corners.push_back(center + rotated);
        }
        
        return corners;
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

    observer_ptr<TransformComponent> transform = nullptr;
};
