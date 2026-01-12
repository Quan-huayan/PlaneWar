export module StarSurvivor.Components.PropertyComponent;

import <string>;
import <sstream>;
import <unordered_map>;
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
    void Serialize(std::stringstream& ss) const override;
    void Deserialize(std::stringstream& ss) override;
    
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
