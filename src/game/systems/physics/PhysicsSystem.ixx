export module StarSurvivor.Systems.PhysicsSystem;

import Utils;
import Framework;
import GameFramework.Components.PhysicsComponent;
import GameFramework.Components.TransformComponent;
import StarSurvivor.Components.BulletComponent;

// 物理系统
export class PhysicsSystem : public ECS::System {
public:
    void Initialize() override {
        RequireComponent<PhysicsComponent>();
        RequireComponent<TransformComponent>();
    }
    
    void Update(float deltaTime) override {
        for (auto entity : GetEntities()) {
            if (auto physics = ECS::GetCoordinator().GetComponent<PhysicsComponent>(entity)) {
                if (auto transform = ECS::GetCoordinator().GetComponent<TransformComponent>(entity)) {
                    physics->transform = transform;
                    physics->Update(deltaTime);
                }
            }
        }
    }
};