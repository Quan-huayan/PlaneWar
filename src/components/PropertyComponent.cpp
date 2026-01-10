module StarSurvivor.Components.PropertyComponent;

import <string>;
import <sstream>;
import <unordered_map>;
import StarSurvivor.Components.PropertyComponent;

void PropertyComponent::Serialize(std::stringstream& ss) const {
    ss << properties.size() << " ";
    for (const auto& [type, property] : properties) {
        ss << static_cast<int>(type) << " " 
           << property.current << " " 
           << property.max << " " 
           << property.baseValue << " " 
           << property.bonusValue << " ";
    }
    ss << isInvincible << " " << invincibleTimer;
}

void PropertyComponent::Deserialize(std::stringstream& ss) {
    size_t count;
    ss >> count;
    
    for (size_t i = 0; i < count; ++i) {
        int typeInt;
        float current, max, base, bonus;
        ss >> typeInt >> current >> max >> base >> bonus;
        
        PropertyType type = static_cast<PropertyType>(typeInt);
        Property property;
        property.current = current;
        property.max = max;
        property.baseValue = base;
        property.bonusValue = bonus;
        
        properties[type] = property;
    }
    
    ss >> isInvincible >> invincibleTimer;
}

void PropertyComponent::AddProperty(PropertyType type, float maxValue, float currentValue) {
    Property property;
    property.max = maxValue;
    property.current = (currentValue < 0.0f) ? maxValue : currentValue;
    property.baseValue = maxValue;
    property.bonusValue = 0.0f;
    
    properties[type] = property;
}

void PropertyComponent::RemoveProperty(PropertyType type) {
    properties.erase(type);
}

bool PropertyComponent::HasProperty(PropertyType type) const {
    return properties.find(type) != properties.end();
}

Property& PropertyComponent::GetProperty(PropertyType type) {
    auto it = properties.find(type);
    if (it != properties.end()) {
        return it->second;
    }
    throw std::runtime_error("Property not found");
}

const Property& PropertyComponent::GetProperty(PropertyType type) const {
    auto it = properties.find(type);
    if (it != properties.end()) {
        return it->second;
    }
    throw std::runtime_error("Property not found");
}

float PropertyComponent::GetCurrentValue(PropertyType type) const {
    return GetProperty(type).current;
}

float PropertyComponent::GetMaxValue(PropertyType type) const {
    return GetProperty(type).max;
}

float PropertyComponent::GetBaseValue(PropertyType type) const {
    return GetProperty(type).baseValue;
}

float PropertyComponent::GetBonusValue(PropertyType type) const {
    return GetProperty(type).bonusValue;
}

float PropertyComponent::GetTotalValue(PropertyType type) const {
    const Property& prop = GetProperty(type);
    return prop.baseValue + prop.bonusValue;
}

void PropertyComponent::SetCurrentValue(PropertyType type, float value) {
    Property& prop = GetProperty(type);
    prop.current = std::max(0.0f, std::min(value, prop.max));
}

void PropertyComponent::SetMaxValue(PropertyType type, float value) {
    Property& prop = GetProperty(type);
    prop.max = std::max(0.0f, value);
    prop.current = std::min(prop.current, prop.max);
}

void PropertyComponent::SetBaseValue(PropertyType type, float value) {
    Property& prop = GetProperty(type);
    prop.baseValue = std::max(0.0f, value);
    prop.max = prop.baseValue + prop.bonusValue;
    prop.current = std::min(prop.current, prop.max);
}

void PropertyComponent::SetBonusValue(PropertyType type, float value) {
    Property& prop = GetProperty(type);
    prop.bonusValue = std::max(0.0f, value);
    prop.max = prop.baseValue + prop.bonusValue;
    prop.current = std::min(prop.current, prop.max);
}

void PropertyComponent::ModifyCurrentValue(PropertyType type, float amount) {
    SetCurrentValue(type, GetCurrentValue(type) + amount);
}

void PropertyComponent::ModifyMaxValue(PropertyType type, float amount) {
    SetMaxValue(type, GetMaxValue(type) + amount);
}

void PropertyComponent::ModifyBaseValue(PropertyType type, float amount) {
    SetBaseValue(type, GetBaseValue(type) + amount);
}

void PropertyComponent::ModifyBonusValue(PropertyType type, float amount) {
    SetBonusValue(type, GetBonusValue(type) + amount);
}

void PropertyComponent::ResetToBaseValues() {
    for (auto& [type, property] : properties) {
        property.bonusValue = 0.0f;
        property.max = property.baseValue;
        property.current = property.max;
    }
}

void PropertyComponent::ResetCurrentValues() {
    for (auto& [type, property] : properties) {
        property.current = property.max;
    }
}
