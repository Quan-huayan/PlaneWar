export module StarSurvivor.Systems.UpgradeSystem;

import std;

import Framework;
import GameFramework.GameObject;
import StarSurvivor.Components.ExperienceComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Systems.UpgradeTypes;

export class UpgradeSystem : public ECS::System {
public:
    void Initialize() override {
        RequireComponent<ExperienceComponent>();
    }
    
    void Update(float deltaTime) override {
    }
    
    // 获取升级选项
    std::vector<UpgradeOption> GetUpgradeOptions(int level) {
        std::vector<UpgradeOption> options;
        
        // 生成3个不同的升级选项
        std::vector<UpgradeType> availableTypes = {
            UpgradeType::WeaponDamage,
            UpgradeType::WeaponFireRate,
            UpgradeType::WeaponSpread,
            UpgradeType::WeaponPierce,
            UpgradeType::HealthIncrease,
            UpgradeType::MovementSpeed,
            UpgradeType::SpecialCooldown
        };
        
        // 根据等级调整升级强度
        float levelFactor = 1.0f + (level - 1) * 0.1f;
        
        // 随机选择3个不同的升级类型
        std::vector<UpgradeType> selectedTypes;
        while (selectedTypes.size() < 3 && !availableTypes.empty()) {
            int index = std::rand() % availableTypes.size();
            selectedTypes.push_back(availableTypes[index]);
            availableTypes.erase(availableTypes.begin() + index);
        }
        
        // 为每个选中的类型创建升级选项
        for (auto type : selectedTypes) {
            UpgradeOption option;
            option.type = type;
            option.tier = 1 + (level - 1) / 3;
            
            // 根据类型设置默认值
            switch (type) {
            case UpgradeType::WeaponDamage:
                option.name = L"武器伤害";
                option.description = L"增加武器伤害";
                option.value = 0.2f * levelFactor;
                break;
            case UpgradeType::WeaponFireRate:
                option.name = L"射击速度";
                option.description = L"增加射击速度";
                option.value = 0.15f * levelFactor;
                break;
            case UpgradeType::WeaponSpread:
                option.name = L"弹幕扩散";
                option.description = L"增加弹幕扩散范围";
                option.value = 0.25f * levelFactor;
                break;
            case UpgradeType::WeaponPierce:
                option.name = L"穿透能力";
                option.description = L"增加子弹穿透次数";
                option.value = 1.0f;
                break;
            case UpgradeType::HealthIncrease:
                option.name = L"生命值提升";
                option.description = L"增加最大生命值";
                option.value = 0.3f * levelFactor;
                break;
            case UpgradeType::MovementSpeed:
                option.name = L"移动速度";
                option.description = L"增加移动速度";
                option.value = 0.15f * levelFactor;
                break;
            case UpgradeType::SpecialCooldown:
                option.name = L"技能冷却";
                option.description = L"减少技能冷却时间";
                option.value = 0.2f * levelFactor;
                break;
            }
            
            options.push_back(option);
        }
        
        return options;
    }
    
    void ApplyUpgrade(GameObject* player, const UpgradeOption& option) {
        auto playerComponent = player->GetComponent<PlayerShipComponent>();
        auto weaponComponent = player->GetComponent<WeaponComponent>();
        auto propertyComponent = player->GetComponent<PropertyComponent>();
        
        if (!playerComponent) return;
        
        switch (option.type) {
        case UpgradeType::WeaponDamage:
            if (weaponComponent) {
                weaponComponent->damageMultiplier *= (1.0f + option.value);
            }
            break;
        case UpgradeType::WeaponFireRate:
            if (weaponComponent) {
                weaponComponent->fireRateMultiplier *= (1.0f - option.value);
            }
            break;
        case UpgradeType::WeaponSpread:
            if (weaponComponent) {
                weaponComponent->spreadMultiplier *= (1.0f + option.value);
            }
            break;
        case UpgradeType::WeaponPierce:
            if (weaponComponent) {
                weaponComponent->pierce += static_cast<int>(option.value);
            }
            break;
        case UpgradeType::HealthIncrease:
            // 单真相源：PropertyComponent::Health（PlayerShipComponent 不再持有血量字段）
            if (propertyComponent) {
                float oldMax = propertyComponent->GetMaxValue(PropertyType::Health);
                float ratio = oldMax > 0 ? propertyComponent->GetCurrentValue(PropertyType::Health) / oldMax : 1.0f;
                float newMax = oldMax * (1.0f + option.value);
                propertyComponent->SetMaxValue(PropertyType::Health, newMax);
                propertyComponent->SetCurrentValue(PropertyType::Health, newMax * ratio);
            }
            break;
        case UpgradeType::MovementSpeed:
            playerComponent->speedMultiplier *= (1.0f + option.value);
            break;
        case UpgradeType::SpecialCooldown:
            playerComponent->cooldownMultiplier *= (1.0f - option.value);
            break;
        case UpgradeType::NewWeapon:
            // 实现新武器逻辑
            break;
        case UpgradeType::NewAbility:
            // 实现新能力逻辑
            break;
        }
    }
};
