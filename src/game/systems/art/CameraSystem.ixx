// CameraSystem.ixx
// 相机跟随系统，用于实现平滑的相机移动和玩家跟随
export module StarSurvivor.Systems.CameraSystem;

import Logger;
import Framework;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.CameraComponent;

export class CameraSystem : public ECS::System {
public:
    void Initialize() override {
        RequireComponent<CameraComponent>();
        RequireComponent<TransformComponent>();
    }
    
    void Update(float deltaTime) override {
        // 找到玩家实体
        ECS::EntityID playerEntity = FindPlayerEntity();

        if (playerEntity == ECS::INVALID_ENTITY_ID) return;

        // 获取玩家位置
        auto playerTransform = ECS::GetCoordinator().GetComponent<TransformComponent>(playerEntity);
        if (!playerTransform) return;

        PointF targetPos = playerTransform->position;
        
        // 更新所有相机
        for (auto entity : GetEntities()) {
            if (auto camera = ECS::GetCoordinator().GetComponent<CameraComponent>(entity)) {
                if (auto cameraTransform = ECS::GetCoordinator().GetComponent<TransformComponent>(entity)) {
                    // 平滑相机移动
                    float smoothFactor = 5.0f; // 平滑因子，值越大相机跟随越快
                    PointF currentPos = cameraTransform->position;
                    PointF newPos = {
                        currentPos.x + (targetPos.x - currentPos.x) * smoothFactor * deltaTime,
                        currentPos.y + (targetPos.y - currentPos.y) * smoothFactor * deltaTime
                    };
                    
                    // 应用新位置
                    cameraTransform->SetPosition(newPos);
                    camera->ClearDirty();
                }
            }
        }
    }
private:
    ECS::EntityID FindPlayerEntity() {
        // 遍历所有实体，查找名称为"Player"的实体
        auto& coordinator = ECS::GetCoordinator();
        auto allEntities = coordinator.GetAllEntities();
        for (auto entityID : allEntities) {
            auto entity = coordinator.GetEntity(entityID).lock();
            if (entity && entity->GetName() == "Player") {
                return entityID;
            }
        }
        return ECS::INVALID_ENTITY_ID;
    }
};
