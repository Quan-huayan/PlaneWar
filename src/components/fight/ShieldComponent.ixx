export module StarSurvivor.Components.ShieldComponent;

import <string>;
import Framework;
import StarSurvivor.Components.PropertyComponent;

export class ShieldComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Shield"; };

    void Update(float deltaTime) {
        if (rechargeTimer > 0) {
            rechargeTimer -= deltaTime;
            if (rechargeTimer <= 0) {
                StartRecharge();
            }
        }

        if (isRecharging) {
            rechargeProgress += deltaTime * rechargeRate;
            if (rechargeProgress >= 1.0f) {
                rechargeProgress = 1.0f;
                isRecharging = false;
            }

            // 更新护盾值
            auto property = ECS::GetCoordinator().GetComponent<PropertyComponent>(entityID);
            if (property && property->HasProperty(PropertyType::Shield)) {
                float maxShield = property->GetMaxValue(PropertyType::Shield);
                float newShield = maxShield * rechargeProgress;
                property->SetCurrentValue(PropertyType::Shield, newShield);
            }
        }
    }

    bool AbsorbDamage(float damage) {
        auto property = ECS::GetCoordinator().GetComponent<PropertyComponent>(entityID);
        if (!property || !property->HasProperty(PropertyType::Shield)) {
            return false;
        }

        float currentShield = property->GetCurrentValue(PropertyType::Shield);
        if (currentShield <= 0) {
            return false;
        }

        // 计算护盾吸收的伤害
        float absorbedDamage = std::min(damage, currentShield);
        property->ModifyCurrentValue(PropertyType::Shield, -absorbedDamage);

        // 如果护盾被打破，开始 recharge timer
        if (property->GetCurrentValue(PropertyType::Shield) <= 0) {
            StartRechargeTimer();
        }

        return true;
    }

    void StartRechargeTimer() {
        rechargeTimer = rechargeDelay;
        isRecharging = false;
        rechargeProgress = 0.0f;
    }

    void StartRecharge() {
        isRecharging = true;
        rechargeProgress = 0.0f;
    }

    float GetShieldPercentage() const {
        auto property = ECS::GetCoordinator().GetComponent<PropertyComponent>(entityID);
        if (!property || !property->HasProperty(PropertyType::Shield)) {
            return 0.0f;
        }

        float current = property->GetCurrentValue(PropertyType::Shield);
        float max = property->GetMaxValue(PropertyType::Shield);
        return max > 0 ? current / max : 0.0f;
    }

    bool isActive = true;
    float rechargeDelay = 5.0f; // 护盾打破后，需要等待5秒才开始恢复
    float rechargeRate = 0.1f; // 每秒恢复10%的护盾
    float rechargeTimer = 0.0f;
    bool isRecharging = false;
    float rechargeProgress = 0.0f;
};