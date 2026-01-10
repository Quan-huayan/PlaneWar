module;

#include "../../pch.h"

export module StarSurvivor.Systems.PickupSystem;

import <unordered_set>;
import Utils;
import Framework;
import StarSurvivor.Components.PickupComponent;

//专职掉落物冷却时间的系统
export class PickupSystem : public ECS::System
{
public:
    void Initialize() override
    {
        RequireComponent<PickupComponent>();
    }
    void Update(float deltaTime) override
    {
        for (auto entity : GetEntities()) {
            if (auto pickup = ECS::GetCoordinator().GetComponent<PickupComponent>(entity)) {
                pickup->Update(deltaTime);
            }
        }
    }
};