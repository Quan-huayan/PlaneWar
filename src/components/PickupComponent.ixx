export module StarSurvivor.Components.PickupComponent;

import <string>;
import <functional>;
import Framework;

export class PickupComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Pickup";};

    enum class PickupType { Health, Shield, Energy, Weapon, Upgrade };
    void Update(float deltaTime);
    void Picked(ECS::EntityID entityPick);

    PickupType type = PickupType::Health;
    float value = 0;
    float lifetime = 10.0f;
    float animationTime = 0;
    bool homing = false;
};
