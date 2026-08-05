export module GameFramework.Components.TransformComponent;

import std;

import Utils;
import Framework;
import Framework.ECS;

// 节点变换组件
export class TransformComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Transform"; }
    void Serialize(Json::JsonValue& out) const override {
        out.Set("positionX", Json::JsonValue::MakeNumber(position.x));
        out.Set("positionY", Json::JsonValue::MakeNumber(position.y));
        out.Set("rotation", Json::JsonValue::MakeNumber(rotation));
        out.Set("scaleX", Json::JsonValue::MakeNumber(scale.x));
        out.Set("scaleY", Json::JsonValue::MakeNumber(scale.y));
        out.Set("positionZ", Json::JsonValue::MakeNumber(positionZ));
    }
    void Deserialize(const Json::JsonValue& in) override {
        position.x = (float)in.Get("positionX").AsNumber();
        position.y = (float)in.Get("positionY").AsNumber();
        rotation = (float)in.Get("rotation").AsNumber();
        scale.x = (float)in.Get("scaleX").AsNumber();
        scale.y = (float)in.Get("scaleY").AsNumber();
        positionZ = (float)in.Get("positionZ").AsNumber();
        dirty = true;
    }
    void SetPosition(float x, float y, float z) { position.x = x,position.y = y,positionZ = z,dirty = true; }
    void SetPosition(const PointF& pos) { position.x = pos.x,position.y = pos.y,dirty = true; }
    void Translate(float dx, float dy) { position.x += dx,position.y += dy,dirty = true; }
    void SetRotation(float angle) { rotation = angle,dirty = true; }
    void Rotate(float deltaAngle) { rotation += deltaAngle,dirty = true; }
    void SetScale(float sx, float sy) { scale.x = sx,scale.y = sy,dirty = true; }
    PointF GetScreenPosition() const { return PointF(position.x, position.y); }
    bool IsDirty() const { return dirty; }
    void ClearDirty() { dirty = false; }

    PointF position = {0,0};
    float rotation = 0;
    PointF scale = {1,1};
    float positionZ = 0;

private:
    bool dirty = true;
};
