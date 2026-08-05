export module StarSurvivor.Components.PickupComponent;

import std;

import Framework;

export class PickupComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Pickup";};

    enum class PickupType { Health, Shield, Energy, Weapon, Upgrade };
    static const char* PickupTypeToString(PickupType t) {
        switch (t) {
        case PickupType::Health: return "Health";
        case PickupType::Shield: return "Shield";
        case PickupType::Energy: return "Energy";
        case PickupType::Weapon: return "Weapon";
        case PickupType::Upgrade: return "Upgrade";
        }
        return "Health";
    }
    static PickupType StringToPickupType(const std::string& s) {
        if (s == "Shield") return PickupType::Shield;
        if (s == "Energy") return PickupType::Energy;
        if (s == "Weapon") return PickupType::Weapon;
        if (s == "Upgrade") return PickupType::Upgrade;
        return PickupType::Health;
    }
    void Serialize(Json::JsonValue& out) const override {
        out.Set("pickupType", Json::JsonValue::MakeString(PickupTypeToString(type)));
        out.Set("value", Json::JsonValue::MakeNumber(value));
        out.Set("lifetime", Json::JsonValue::MakeNumber(lifetime));
        out.Set("homing", Json::JsonValue::MakeBool(homing));
    }
    void Deserialize(const Json::JsonValue& in) override {
        // 缺失字段保留默认值
        auto& t = in.Get("pickupType");
        if (t.IsString()) type = StringToPickupType(t.AsString());
        value = in.GetNumberOr("value", value);
        lifetime = in.GetNumberOr("lifetime", lifetime);
        homing = in.GetBoolOr("homing", homing);
    }

    void Update(float deltaTime);
    void Picked(ECS::EntityID entityPick);

    PickupType type = PickupType::Health;
    float value = 0;
    float lifetime = 10.0f;
    float animationTime = 0;
    bool homing = false;
};
