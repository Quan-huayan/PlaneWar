export module StarSurvivor.Components.BulletComponent;

import std;

import Utils;
import Framework;
import StarSurvivor.Events;

export class BulletComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Bullet"; }
    enum class BulletType { Normal, Piercing, Explosive, Homing, Slow, Poison, Magic };
    static const char* BulletTypeToString(BulletType t) {
        switch (t) {
        case BulletType::Normal: return "Normal";
        case BulletType::Piercing: return "Piercing";
        case BulletType::Explosive: return "Explosive";
        case BulletType::Homing: return "Homing";
        case BulletType::Slow: return "Slow";
        case BulletType::Poison: return "Poison";
        case BulletType::Magic: return "Magic";
        }
        return "Normal";
    }
    static BulletType StringToBulletType(const std::string& s) {
        if (s == "Piercing") return BulletType::Piercing;
        if (s == "Explosive") return BulletType::Explosive;
        if (s == "Homing") return BulletType::Homing;
        if (s == "Slow") return BulletType::Slow;
        if (s == "Poison") return BulletType::Poison;
        if (s == "Magic") return BulletType::Magic;
        return BulletType::Normal;
    }
    void Serialize(Json::JsonValue& out) const override {
        out.Set("bulletType", Json::JsonValue::MakeString(BulletTypeToString(bulletType)));
        out.Set("damage", Json::JsonValue::MakeNumber(damage));
        out.Set("friendly", Json::JsonValue::MakeBool(friendly));
        out.Set("lifetime", Json::JsonValue::MakeNumber(lifetime));
        out.Set("speed", Json::JsonValue::MakeNumber(speed));
    }
    void Deserialize(const Json::JsonValue& in) override {
        // 缺失字段保留默认值（Prefab 可省略非必需字段）
        auto& bt = in.Get("bulletType");
        if (bt.IsString()) bulletType = StringToBulletType(bt.AsString());
        damage = in.GetNumberOr("damage", damage);
        friendly = in.GetBoolOr("friendly", friendly);
        lifetime = in.GetNumberOr("lifetime", lifetime);
        speed = in.GetNumberOr("speed", speed);
    }
    
    enum class DamageType { Physical, Magic, Fire, Ice, Lightning, Shadow, Light };
    virtual void Update(float deltaTime) {
        lifetime -= deltaTime;
        if (lifetime <= 0) {
            // DeferDestroy：立即失活 + 帧末统一销毁（不经事件，无延迟窗口）
            ECS::GetCoordinator().DeferDestroy(entityID);
        }
    }

    BulletType bulletType = BulletType::Normal;
    float damage = 10.0f;
    bool friendly = true;
    float lifetime = 2.0f;
    bool piercing = false;
    int pierceCount = 0;
    float speed = 500.0f;
    float size = 8.0f;
    float explosionRadius = 0.0f;
    float homingStrength = 0.0f;
    float slowFactor = 0.0f;
    float slowDuration = 0.0f;
    float poisonDamage = 0.0f;
    float poisonDuration = 0.0f;
    DamageType damageType = DamageType::Physical;
    ColorF color = ColorF(1.0f, 1.0f, 1.0f);
};
