module;

#include "../../pch.h"

export module StarSurvivor.Systems.EffectSystem;

import <unordered_set>;
import Utils;
import Framework;
import StarSurvivor.Components.ExplosionComponent;
import StarSurvivor.Components.ParticleEffectComponent;
import StarSurvivor.Components.FlashEffectComponent;

//特效系统
export class EffectSystem : public ECS::System
{
public:
    void Initialize() override
    {
        RequireComponent<ExplosionComponent>();
        RequireComponent<ParticleEffectComponent>();
        RequireComponent<FlashEffectComponent>();
    }
    void Update(float deltaTime) override
    {
        // 更新爆炸效果
        for (auto entity : ECS::GetCoordinator().GetEntitiesWithComponents<ExplosionComponent>()) {
            if (auto explosion = ECS::GetCoordinator().GetComponent<ExplosionComponent>(entity)) {
                explosion->Update(deltaTime);
            }
        }
        
        // 更新粒子效果
        for (auto entity : ECS::GetCoordinator().GetEntitiesWithComponents<ParticleEffectComponent>()) {
            if (auto particleEffect = ECS::GetCoordinator().GetComponent<ParticleEffectComponent>(entity)) {
                particleEffect->Update(deltaTime);
            }
        }
        
        // 更新闪光效果
        for (auto entity : ECS::GetCoordinator().GetEntitiesWithComponents<FlashEffectComponent>()) {
            if (auto flashEffect = ECS::GetCoordinator().GetComponent<FlashEffectComponent>(entity)) {
                flashEffect->Update(deltaTime);
            }
        }
    }
};