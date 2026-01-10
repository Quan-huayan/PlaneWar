export module StarSurvivor.Components.ExplosionComponent;

import <string>;
import <memory>;

import Framework;
import StarSurvivor.Components.SpriteComponent;

export class ExplosionComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Explosion"; };
    void Update(float deltaTime);

    float duration = 0.5f;
    float maxDuration = 0.5f;
    float damage = 10.0f;
    float currentSize = 32.0f;
    float growthRate = 64.0f;

    std::shared_ptr<SpriteComponent> sprite;
};
