// CollisionSystem.ixx
export module StarSurvivor.Systems.CollisionSystem;

import <algorithm>;
import <execution>;
import <ranges>;
import <mutex>;
import <future>;
import <numeric>;
import <cmath>;
import <unordered_set>;
import <vector>;
import <string>;
import Framework;
import Framework.Scene;
import StarSurvivor.Components.CollisionComponent;
import StarSurvivor.Events;


// 碰撞处理系统
export class CollisionSystem : public ECS::System {
public:
    void Initialize() override;
    void Update(float deltaTime) override;
    void CheckCollision(ECS::EntityID entity1, ECS::EntityID entity2);
    void HandleCollision(ECS::EntityID entity, std::shared_ptr<CollisionEvent> event);
    Scene* GetCurrentScene();
private:
    // Collision 事件处理
    void HandleBulletCollision(ECS::EntityID bulletEntity, ECS::EntityID attackEntity);
    void HandlePlayerEnemyCollision(ECS::EntityID playerEntity, ECS::EntityID enemyEntity);
    void HandlePickupCollision(ECS::EntityID playerEntity, ECS::EntityID pickupEntity);
    void OnEnemyDefeated(ECS::EntityID enemyEntity);
    void SpawnDrop(ECS::EntityID enemyEntity);
    void SpawnHealthPickup(ECS::EntityID enemyEntity);
    void SpawnShieldPickup(ECS::EntityID enemyEntity);
    void SpawnEnergyPickup(ECS::EntityID enemyEntity);
    void DestroyBullet(ECS::EntityID bulletEntity);
    void CreateExplosion(ECS::EntityID entity);
private:
    // 实体 AABBs
    struct Entry { 
        ECS::EntityID id; 
        float minX, maxX, minY, maxY; 
        
        // 用于排序
        bool operator<(const Entry& other) const {
            return minX < other.minX;
        }
    };
    void CheckGridPairs(const std::vector<Entry>& gridA, const std::vector<Entry>& gridB);
};