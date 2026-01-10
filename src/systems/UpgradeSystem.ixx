export module StarSurvivor.Systems.UpgradeSystem;

import <vector>;
import <set>;
import <string>;

import Framework;
import Framework.GameObject;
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
    
    void ApplyUpgrade(GameObject* player, const UpgradeOption& option) {
        auto playerComponent = player->GetComponent<PlayerShipComponent>();
        auto weaponComponent = player->GetComponent<WeaponComponent>();
        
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
            playerComponent->maxHealth *= (1.0f + option.value);
            playerComponent->currentHealth = playerComponent->maxHealth;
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
