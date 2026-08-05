module;

#define M_PI 3.141592653589

export module StarSurvivor.Components.TrackBulletComponent;

import std;

import Framework;
import GameFramework.Components.ScriptComponent;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.PhysicsComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.EnemyComponent;

// 子弹跟踪组件
export class TrackBulletComponent : public ScriptComponent {
public:
    constexpr std::string GetName() const override { return "TrackBullet"; }
    
    // 不重写 Start：外部可经 SetTrackRange/SetTurnSpeed 预先配置，
    // 未配置时使用类内默认值（trackRange=3000, turnSpeed=600）
    void Deserialize(const Json::JsonValue& in) override {
        // 缺失字段保留默认值（Prefab 数据驱动）
        trackRange = in.GetNumberOr("trackRange", trackRange);
        turnSpeed = in.GetNumberOr("turnSpeed", turnSpeed);
    }

    void SetTarget(ECS::EntityID entity) {
        targetEntity = ECS::GetCoordinator().GetEntity(entity);
    }
    
    void Update(float deltaTime) override {
        if (!entity.lock()) return;
        
        // 获取子弹的变换组件和物理组件
        auto transform = GetComponent<TransformComponent>();
        auto physics = GetComponent<PhysicsComponent>();
        if (!transform || !physics) return;
        
        // 如果没有目标，寻找目标
        if (!targetEntity.lock()) {
            FindTarget();
        }
        
        // 跟踪目标
        if (auto target = targetEntity.lock()) {
            TrackTarget(target, transform, physics, deltaTime);
        }
    }
    
    // 设置跟踪范围
    void SetTrackRange(float range) {
        trackRange = range;
    }
    
    // 设置转向速度
    void SetTurnSpeed(float speed) {
        turnSpeed = speed;
    }
    
private:
    // 寻找目标
    void FindTarget() {
        auto& coordinator = ECS::GetCoordinator();
        auto bullet = GetComponent<BulletComponent>();
        if (!bullet) return;
        
        // 获取所有敌方实体（这里简化处理，实际应该根据子弹类型判断目标）
        // 注意：这里需要根据实际的敌人组件类型进行修改
        auto enemyEntities = coordinator.GetEntitiesWithComponents<TransformComponent, EnemyComponent>();
        
        float closestDistance = trackRange;
        ECS::EntityID closestEnemy = ECS::INVALID_ENTITY_ID;
        
        auto transform = GetComponent<TransformComponent>();
        if (!transform) return;
        
        // 寻找最近的敌人
        for (auto enemy : enemyEntities) {
            auto enemyTransform = ECS::GetCoordinator().GetComponent<TransformComponent>(enemy);
            if (!enemyTransform) continue;
            
            // 计算距离
            float distance = std::sqrt(pow(enemyTransform->position.x - transform->position.x, 2) + 
                                 pow(enemyTransform->position.y - transform->position.y, 2));
            
            // 找到最近的敌人
            if (distance < closestDistance) {
                closestDistance = distance;
                closestEnemy = enemy;
            }
        }
        
        // 设置目标
        if (closestEnemy != ECS::INVALID_ENTITY_ID) {
            targetEntity = ECS::GetCoordinator().GetEntity(closestEnemy);
        }
    }
    
    // 跟踪目标
    void TrackTarget(std::shared_ptr<ECS::Entity> target, 
                    std::shared_ptr<TransformComponent> bulletTransform, 
                    std::shared_ptr<PhysicsComponent> bulletPhysics, 
                    float deltaTime) {
        // 获取目标的变换组件
        auto targetTransform = target->GetComponent<TransformComponent>();
        if (!targetTransform) return;
        
        // 计算到目标的方向向量
        float dx = targetTransform->position.x - bulletTransform->position.x;
        float dy = targetTransform->position.y - bulletTransform->position.y;
        float distance = sqrt(dx * dx + dy * dy);
        
        // 如果目标在跟踪范围内，调整子弹方向
        if (distance < trackRange) {
            // 计算目标方向的角度
            float targetAngle = atan2(dy, dx);
            
            // 计算当前子弹方向的角度
            float currentAngle = atan2(bulletPhysics->velocity.y, bulletPhysics->velocity.x);
            
            // 计算角度差
            float angleDiff = targetAngle - currentAngle;
            
            // 归一化角度差到 [-π, π]
            while (angleDiff > M_PI) angleDiff -= 2 * M_PI;
            while (angleDiff < -M_PI) angleDiff += 2 * M_PI;
            
            // 限制转向速度
            float maxTurn = turnSpeed * deltaTime;
            angleDiff = std::max(-maxTurn, std::min(maxTurn, angleDiff));
            
            // 计算新的角度
            float newAngle = currentAngle + angleDiff;
            
            // 计算子弹速度大小
            float speed = sqrt(bulletPhysics->velocity.x * bulletPhysics->velocity.x + 
                              bulletPhysics->velocity.y * bulletPhysics->velocity.y);
            
            // 设置新的速度方向
            bulletPhysics->velocity.x = cos(newAngle) * speed;
            bulletPhysics->velocity.y = sin(newAngle) * speed;
        }
    }
    
    float trackRange = 3000.0f; // 跟踪范围
    float turnSpeed = 600.0f; // 转向速度
    std::weak_ptr<ECS::Entity> targetEntity; // 目标实体
};
