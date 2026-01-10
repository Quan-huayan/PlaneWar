module;

#include "../../pch.h"

export module StarSurvivor.Systems.EntityExpiredSystem;

import <unordered_set>;
import Utils;
import Framework;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.CameraComponent;
import StarSurvivor.Events;

// 控制组件数目的系统
export class EntityExpiredSystem : public ECS::System
{
public:
    std::unordered_set<ECS::EntityID> entityExcept; 
    float autoExpireDistance = 1000.0f; // 自动过期距离
    
    void Initialize() override
    {
        RequireComponent<TransformComponent>();
        ECS::GetCoordinator().GetEventManager().Subscribe<EntityDestroyedEvent>(
        [](auto entity, auto event){
            ECS::GetCoordinator().DestroyEntity(entity);
        });
    }
    
    void AddExcept(ECS::EntityID entity)
    {
        entityExcept.insert(entity);
    }
    
    void Update(float deltaTime) override
    {
        // 查找主相机
        ECS::EntityID mainCameraEntity = ECS::INVALID_ENTITY_ID;
        
        // 遍历所有具有CameraComponent的实体查找主相机
        auto& coordinator = ECS::GetCoordinator();
        auto cameraEntities = coordinator.GetEntitiesWithComponents<CameraComponent>();
        for (auto entity : cameraEntities) {
            if (auto camera = coordinator.GetComponent<CameraComponent>(entity)) {
                if (camera->isMainCamera) {
                    mainCameraEntity = entity;
                    break;
                }
            }
        }
        
        if (mainCameraEntity == ECS::INVALID_ENTITY_ID) return;
        
        auto cameraComponent = coordinator.GetComponent<CameraComponent>(mainCameraEntity);
        auto cameraTransform = coordinator.GetComponent<TransformComponent>(mainCameraEntity);
        
        if (!cameraComponent || !cameraTransform) return;
        
        PointF cameraPos = cameraTransform->position;
        
        // 距离相机过远自动清理
        for (auto entity : GetEntities()) {
            if (entityExcept.find(entity) == entityExcept.end())
            {
                if (auto transform = coordinator.GetComponent<TransformComponent>(entity)) {
                    float distance = static_cast<float>(std::sqrt(std::pow(transform->position.x - cameraPos.x, 2) + std::pow(transform->position.y - cameraPos.y, 2)));
                    if (distance > autoExpireDistance)
                    {
                        coordinator.GetEventManager().Emit<EntityDestroyedEvent>(entity);
                    }
                }
            }
        }
    }
};