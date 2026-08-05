export module StarSurvivor.Components.PropertyComponent;

import std;


import Framework;

export enum class PropertyType {
    Health,
    Energy,
    Attack,
    Defense,
    Speed,
    MagicPower,
    Luck,
    Experience,
    Shield
};

export struct Property {
    float current;
    float max;
    float baseValue;
    float bonusValue;
};

export class PropertyComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Property"; };
    static const char* PropertyTypeToString(PropertyType type) {
        switch (type) {
        case PropertyType::Health: return "Health";
        case PropertyType::Energy: return "Energy";
        case PropertyType::Attack: return "Attack";
        case PropertyType::Defense: return "Defense";
        case PropertyType::Speed: return "Speed";
        case PropertyType::MagicPower: return "MagicPower";
        case PropertyType::Luck: return "Luck";
        case PropertyType::Experience: return "Experience";
        case PropertyType::Shield: return "Shield";
        }
        return "Health";
    }
    static PropertyType StringToPropertyType(const std::string& s) {
        if (s == "Energy") return PropertyType::Energy;
        if (s == "Attack") return PropertyType::Attack;
        if (s == "Defense") return PropertyType::Defense;
        if (s == "Speed") return PropertyType::Speed;
        if (s == "MagicPower") return PropertyType::MagicPower;
        if (s == "Luck") return PropertyType::Luck;
        if (s == "Experience") return PropertyType::Experience;
        if (s == "Shield") return PropertyType::Shield;
        return PropertyType::Health;
    }
    void Serialize(Json::JsonValue& out) const override {
        for (auto const& [type, prop] : properties) {
            auto p = Json::JsonValue::MakeObject();
            p.Set("current", Json::JsonValue::MakeNumber(prop.current));
            p.Set("max", Json::JsonValue::MakeNumber(prop.max));
            p.Set("baseValue", Json::JsonValue::MakeNumber(prop.baseValue));
            p.Set("bonusValue", Json::JsonValue::MakeNumber(prop.bonusValue));
            out.Set(PropertyTypeToString(type), std::move(p));
        }
    }
    void Deserialize(const Json::JsonValue& in) override {
        in.ForEachObject([&](const std::string& key, const Json::JsonValue& v) {
            auto type = StringToPropertyType(key);
            AddProperty(type, (float)v.Get("max").AsNumber(), (float)v.Get("current").AsNumber());
            SetBaseValue(type, (float)v.Get("baseValue").AsNumber());
            SetBonusValue(type, (float)v.Get("bonusValue").AsNumber());
        });
    }

    
    // 属性操作方法
    void AddProperty(PropertyType type, float maxValue, float currentValue = -1.0f);
    void RemoveProperty(PropertyType type);
    bool HasProperty(PropertyType type) const;
    
    // 获取属性值
    float GetCurrentValue(PropertyType type) const;
    float GetMaxValue(PropertyType type) const;
    float GetBaseValue(PropertyType type) const;
    float GetBonusValue(PropertyType type) const;
    float GetTotalValue(PropertyType type) const;
    
    // 设置属性值
    void SetCurrentValue(PropertyType type, float value);
    void SetMaxValue(PropertyType type, float value);
    void SetBaseValue(PropertyType type, float value);
    void SetBonusValue(PropertyType type, float value);
    
    // 修改属性值
    void ModifyCurrentValue(PropertyType type, float amount);
    void ModifyMaxValue(PropertyType type, float amount);
    void ModifyBaseValue(PropertyType type, float amount);
    void ModifyBonusValue(PropertyType type, float amount);
    
    // 其他功能
    void ResetToBaseValues();
    void ResetCurrentValues();
    
    // 兼容HealthComponent的属性
    bool isInvincible = false;
    float invincibleTimer = 0;
    
private:
    std::unordered_map<PropertyType, Property> properties;
    Property& GetProperty(PropertyType type);
    const Property& GetProperty(PropertyType type) const;
};
