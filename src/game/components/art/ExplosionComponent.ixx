export module StarSurvivor.Components.ExplosionComponent;

import std;

import Framework;
import GameFramework.Components.SpriteComponent;

export class ExplosionComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Explosion"; };
    void Serialize(Json::JsonValue& out) const override {
        out.Set("duration", Json::JsonValue::MakeNumber(duration));
        out.Set("maxDuration", Json::JsonValue::MakeNumber(maxDuration));
        out.Set("damage", Json::JsonValue::MakeNumber(damage));
        out.Set("currentSize", Json::JsonValue::MakeNumber(currentSize));
        out.Set("growthRate", Json::JsonValue::MakeNumber(growthRate));
    }
    void Deserialize(const Json::JsonValue& in) override {
        duration = (float)in.Get("duration").AsNumber();
        maxDuration = (float)in.Get("maxDuration").AsNumber();
        damage = (float)in.Get("damage").AsNumber();
        currentSize = (float)in.Get("currentSize").AsNumber();
        growthRate = (float)in.Get("growthRate").AsNumber();
    }

    void Update(float deltaTime);

    float duration = 0.5f;
    float maxDuration = 0.5f;
    float damage = 10.0f;
    float currentSize = 32.0f;
    float growthRate = 64.0f;

    std::shared_ptr<SpriteComponent> sprite;
};
