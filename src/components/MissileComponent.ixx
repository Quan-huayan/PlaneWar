export module StarSurvivor.Components.MissileComponent;

import <string>;

import StarSurvivor.Components.BulletComponent;

export class MissileComponent : public BulletComponent {
public:
    constexpr std::string GetName() const override { return "Missile"; }
    void Update(float deltaTime) override {
        BulletComponent::Update(deltaTime);
        if (homing) {
            homing ^= homing;
            // Homing logic can be implemented by querying scene/targets
        }
    }

    bool homing = false;
    float explosionRadius = 50.0f;
    float turnRate = 90.0f;
};
