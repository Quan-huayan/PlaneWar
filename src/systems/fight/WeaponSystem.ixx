module;

#include "../../pch.h"

export module StarSurvivor.Systems.WeaponSystem;

import <unordered_set>;
import Utils;
import Framework;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.TrackBulletComponent;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.PhysicsComponent;

//专职武器和子弹冷却时间更新的系统
export class WeaponSystem : public ECS::System
{
public:
    void Initialize() override
    {
        // 不需要同时Require两个组件，因为武器和子弹是不同的实体
    }
    void Update(float deltaTime) override
    {
        // 处理所有带有WeaponComponent的实体
        auto weaponEntities = ECS::GetCoordinator().GetEntitiesWithComponents<WeaponComponent>();
        for (auto entity : weaponEntities) {
            if (auto weapon = entity->GetComponent<WeaponComponent>()) {
                weapon->Update(deltaTime);
            }
        }
        
        // 处理所有带有BulletComponent的实体
        auto bulletEntities = ECS::GetCoordinator().GetEntitiesWithComponents<BulletComponent>();
        for (auto entity : bulletEntities) {
            if (auto bullet = entity->GetComponent<BulletComponent>()) {
                bullet->Update(deltaTime);
            }
        }
    }
    
    // 创建跟踪子弹
    std::shared_ptr<ECS::Entity> CreateTrackBullet(const PointF& position, float angle, float speed, float damage, bool isPlayerBullet)
    {
        auto& coordinator = ECS::GetCoordinator();
        
        // 创建子弹实体
        auto bulletEntity = coordinator.CreateEntity();
        
        // 添加变换组件
        auto transform = coordinator.AddComponent<TransformComponent>(bulletEntity);
        if (transform) {
            transform->position = position;
            transform->rotation = angle;
        }
        
        // 添加物理组件
        auto physics = coordinator.AddComponent<PhysicsComponent>(bulletEntity);
        if (physics) {
            float rad = angle * 3.141592f / 180.0f;
            physics->velocity.x = cos(rad) * speed;
            physics->velocity.y = sin(rad) * speed;
        }
        
        // 添加子弹组件
        auto bullet = coordinator.AddComponent<BulletComponent>(bulletEntity);
        if (bullet) {
            bullet->damage = damage;
            bullet->friendly = isPlayerBullet;
            bullet->lifetime = 2.0f;
        }
        
        // 添加跟踪子弹组件
        auto trackBullet = coordinator.AddComponent<TrackBulletComponent>(bulletEntity);
        if (trackBullet) {
            trackBullet->SetTrackRange(300.0f);
            trackBullet->SetTurnSpeed(5.0f);
            // 初始化脚本组件
            trackBullet->Start();
        }
        
        return bulletEntity;
    }
};