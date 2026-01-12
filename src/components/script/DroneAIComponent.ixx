export module StarSurvivor.Components.DroneAIScriptComponent;

import <string>;
import <memory>;

import Framework;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.ScriptComponent;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.PhysicsComponent;

// 无人机AI组件
export class DroneAIComponent : public ScriptComponent {
public:
    constexpr std::string GetName() const override { return "DroneAI"; }
    
    void Start() override {
        // 初始化无人机状态
        isFollowing = true;
        followDistance = 50.0f;
        fireRate = 1.0f;
        fireTimer = 0.0f;
    }
    
    void Update(float deltaTime) override {
        if (!entity.lock()) return;
        
        // 获取无人机的变换组件
        auto transform = GetComponent<TransformComponent>();
        if (!transform) return;
        
        // 获取玩家实体
        auto playerID = GetPlayerEntity();
        if (playerID == ECS::INVALID_ENTITY_ID) return;

        auto player = ECS::GetCoordinator().GetEntity(playerID).lock();
        if (!player) return;
        
        // 获取玩家的变换组件
        auto playerTransform = player->GetComponent<TransformComponent>();
        if (!playerTransform) return;
        
        // 跟随玩家
        if (isFollowing) {
            FollowPlayer(playerTransform, transform, deltaTime);
        }
        
        // 攻击敌人
        AttackEnemies(deltaTime);
    }
    
    // 设置跟随距离
    void SetFollowDistance(float distance) {
        followDistance = distance;
    }
    
    // 设置开火速率
    void SetFireRate(float rate) {
        fireRate = rate;
    }

    float angleFollow = 0.0f;
    
private:
    // 获取玩家实体
    ECS::EntityID GetPlayerEntity() {
        auto& coordinator = ECS::GetCoordinator();
        auto entities = coordinator.GetEntitiesWithComponents<PlayerShipComponent>();
        if (!entities.empty()) {
            return entities[0];
        }
        return ECS::INVALID_ENTITY_ID;
    }
    
    // 跟随玩家
    void FollowPlayer(std::shared_ptr<TransformComponent> playerTransform, std::shared_ptr<TransformComponent> droneTransform, float deltaTime) {
        // 计算目标位置（玩家周围的偏移位置）
        float targetX = playerTransform->position.x + cos(angleFollow / 180 * 3.141592653) * followDistance;
        float targetY = playerTransform->position.y + sin(angleFollow / 180 * 3.141592653) * followDistance;
        
        // 平滑移动到目标位置
        float moveSpeed = 5.0f;
        droneTransform->position.x += (targetX - droneTransform->position.x) * moveSpeed * deltaTime;
        droneTransform->position.y += (targetY - droneTransform->position.y) * moveSpeed * deltaTime;
    }
    
    // 攻击敌人
    void AttackEnemies(float deltaTime) {
        fireTimer += deltaTime;
        if (fireTimer >= 1.0f / fireRate) {
            fireTimer = 0.0f;

            auto transform = GetComponent<TransformComponent>();
            if(!transform) return;

            // 寻找最近的敌人
            auto enemies = ECS::GetCoordinator().GetEntitiesWithComponents<EnemyComponent>();
            ECS::EntityID enemyID = ECS::INVALID_ENTITY_ID;
            float distanceMin = 10000000.0f;//TODO：设置成正无穷大
            for(auto enemy: enemies)
            {
                auto enemyTransform = ECS::GetCoordinator().GetComponent<TransformComponent>(enemy);

                //计算距离
                float distance = (enemyTransform->position.x - transform->position.x)*(enemyTransform->position.x - transform->position.x)
                +((enemyTransform->position.y - transform->position.y))*((enemyTransform->position.y - transform->position.y));

                if(distance < distanceMin)
                {
                    distanceMin = distance;
                    enemyID = enemy;
                }
            }

            // 开火
            if(enemyID != ECS::INVALID_ENTITY_ID)
            {
                auto weapon = GetComponent<WeaponComponent>();
                weapon -> Shoot(transform -> position, transform -> rotation);
            }
        }
    }
    
    bool isFollowing = true; // 是否跟随玩家
    float followDistance = 90.0f; // 跟随距离
    float fireRate = 1.0f; // 开火速率（每秒发射次数）
    float fireTimer = 0.0f; // 开火计时器
};