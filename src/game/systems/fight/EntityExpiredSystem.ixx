module;


export module StarSurvivor.Systems.EntityExpiredSystem;


import Utils;
import Logger;
import Framework;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.CameraComponent;
import StarSurvivor.Events;

// 控制组件数目的系统
export class EntityExpiredSystem : public ECS::System
{
public:
    std::unordered_set<ECS::EntityID> entityExcept;
    float autoExpireMargin = 150.0f; // 出屏余量（实体完全飞出视口此距离后销毁）
    
    void Initialize() override
    {
        RequireComponent<TransformComponent>();
        // 实体销毁不经过事件：单线程下实体遍历均为副本（GetEntities 值返回），
        // 系统 Update 中直接 DestroyEntity 安全，且无"已死仍活跃一帧"的延迟窗口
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

        // 出屏自动清理：按主相机视口边界（世界坐标）+ 余量判断
        // （不用"到相机距离"：宽屏下对角半距可能超阈值导致屏幕角落实体被误清理，
        //   且拖停在屏边的实体距离不足永不销毁——堆积在屏幕边缘）
        RectF viewBounds = cameraComponent->GetViewBounds();
        viewBounds.left -= autoExpireMargin;
        viewBounds.top -= autoExpireMargin;
        viewBounds.right += autoExpireMargin;
        viewBounds.bottom += autoExpireMargin;

        for (auto entity : GetEntities()) {
            if (entityExcept.find(entity) == entityExcept.end())
            {
                if (auto transform = coordinator.GetComponent<TransformComponent>(entity)) {
                    const PointF& pos = transform->position;
                    if (pos.x < viewBounds.left || pos.x > viewBounds.right ||
                        pos.y < viewBounds.top || pos.y > viewBounds.bottom) {
                        // DeferDestroy：立即失活（本帧后续系统不再见），帧末统一销毁
                        coordinator.DeferDestroy(entity);
                    }
                }
            }
        }
    }
};