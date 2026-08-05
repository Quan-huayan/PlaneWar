// CollisionRules.ixx — 游戏碰撞规则（伤害/计分/掉落/爆炸）
// 订阅通用碰撞事件（由 GameFramework.Physics.CollisionSystem 发出）并应用游戏规则
export module StarSurvivor.Systems.CollisionRules;

import std;

import Framework;
import GameFramework.Scene;
import GameFramework.GameObject;
import GameFramework.Components.CollisionComponent;
import GameFramework.Physics.Events;
import StarSurvivor.Systems.GameManagerSystem;

// 游戏碰撞规则系统
export class CollisionRules : public ECS::System {
public:
    void Initialize() override;
    void Update(float deltaTime) override {}
    void HandleCollision(ECS::EntityID entity, std::shared_ptr<CollisionEvent> event);
    Scene* GetCurrentScene();
private:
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
};
