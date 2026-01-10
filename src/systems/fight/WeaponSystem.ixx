module;

#include "../../pch.h"

export module StarSurvivor.Systems.WeaponSystem;

import <unordered_set>;
import Utils;
import Framework;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.BulletComponent;

//专职武器和子弹冷却时间更新的系统
export class WeaponSystem : public ECS::System
{
public:
    void Initialize() override
    {
        RequireComponent<WeaponComponent>();
        RequireComponent<BulletComponent>();
    }
    void Update(float deltaTime) override
    {
        for (auto entity : GetEntities()) {
            if (auto bullet = ECS::GetCoordinator().GetComponent<BulletComponent>(entity)) {
                bullet->Update(deltaTime);
            }
            else if (auto weapon = ECS::GetCoordinator().GetComponent<WeaponComponent>(entity)) {
                weapon->Update(deltaTime);
            }
        }
    }
};