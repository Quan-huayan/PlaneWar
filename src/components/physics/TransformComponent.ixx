export module StarSurvivor.Components.TransformComponent;

import <string>;
import <sstream>;
import Utils;
import Framework.ECS;

// 节点变换组件
export class TransformComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Transform"; }    
    void Serialize(std::stringstream& ss) const {
        ss << position.x << " " << position.y << " " << positionZ << " "
        << rotation << " " << scale.x << " " << scale.y;
    }
    void Deserialize(std::stringstream& ss) {
        ss >> position.x >> position.y >> positionZ >> rotation >> scale.x >> scale.y;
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
