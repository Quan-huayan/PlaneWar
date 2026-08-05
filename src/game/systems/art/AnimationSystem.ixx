export module StarSurvivor.Systems.AnimationSystem;

import Framework;
import GameFramework.Components.AnimationComponent;

export class AnimationSystem : public ECS::System {
public:
    void Initialize() override {
        RequireComponent<AnimationComponent>();
    }
    
    void Update(float deltaTime) override {
        for (auto entity : GetEntities()) {
            if (auto anim = ECS::GetCoordinator().GetComponent<AnimationComponent>(entity)) {
                anim->Update(deltaTime);
            }
        }
    }
};