// CollisionRules.cpp — 游戏碰撞规则实现
module StarSurvivor.Systems.CollisionRules;

import std;

import Logger;
import Utils;
import GameFramework;
import GameFramework.Components.SpriteComponent;
import GameFramework.Components.CollisionComponent;
import GameFramework.Components.TransformComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.ExplosionComponent;
import StarSurvivor.Components.PickupComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;
import GameFramework.Components.GameStateComponent;
import StarSurvivor.Components.ExperienceComponent;
import StarSurvivor.Components.BossComponent;
import StarSurvivor.Events;
import StarSurvivor.Systems.Tools.PrefabFactory;
import StarSurvivor.Balance;

// 游戏碰撞规则系统：订阅通用碰撞事件并应用游戏规则
void CollisionRules::Initialize() {
    { std::FILE* f = std::fopen("collision.log", "a"); if (f) { std::fprintf(f, "cr-init: em=%p\n", (void*)eventManager); std::fclose(f); } }
    eventManager->Subscribe<CollisionEvent>(
        [this](auto entity, auto event){
            this->HandleCollision(entity,event);
        });
}

// CollisionEvent 的 Handler
void CollisionRules::HandleCollision(ECS::EntityID entity, std::shared_ptr<CollisionEvent> event)
{
    auto entity1 = entity;
    auto entity2 = event->otherEntity;
    auto collider1 = event->collider1;
    auto collider2 = event->collider2;

    GameObject obj1(entity1);
    GameObject obj2(entity2);

    // 为了线程安全，碰撞处理需要使用事件机制
    // 子弹碰撞
    if (obj1.HasComponent<BulletComponent>()) {
        HandleBulletCollision(entity1, entity2);
    } else if (obj2.HasComponent<BulletComponent>()) {
        HandleBulletCollision(entity2, entity1);
    }

    // 玩家与敌人碰撞
    else if (obj1.HasComponent<PlayerShipComponent>() && obj2.HasComponent<EnemyComponent>()) {
        HandlePlayerEnemyCollision(entity1, entity2);
    } else if (obj2.HasComponent<PlayerShipComponent>() && obj1.HasComponent<EnemyComponent>()) {
        HandlePlayerEnemyCollision(entity2, entity1);
    }

    // 玩家/敌人与掉落物碰撞
    else if (obj1.HasComponent<PickupComponent>()) {
        HandlePickupCollision(entity1, entity2);
    } else if (obj2.HasComponent<PickupComponent>()) {
        HandlePickupCollision(entity2, entity1);
    }

    // 触发碰撞事件

    if (collider1->onCollisionEnter) {
        collider1->onCollisionEnter(entity2);
    }
    if (collider2->onCollisionEnter) {
        collider2->onCollisionEnter(entity1);
    }
}

void CollisionRules::HandleBulletCollision(ECS::EntityID bulletEntity, ECS::EntityID attackEntity) {
    { std::FILE* f = std::fopen("collision.log", "a"); if (f) { std::fprintf(f, "bullet: %d -> %d\n", (int)bulletEntity, (int)attackEntity); std::fclose(f); } }
    auto bullet = ECS::GetCoordinator().GetComponent<BulletComponent>(bulletEntity);
    auto enemy = ECS::GetCoordinator().GetComponent<EnemyComponent>(attackEntity);
    auto boss = ECS::GetCoordinator().GetComponent<BossComponent>(attackEntity);
    auto player = ECS::GetCoordinator().GetComponent<PlayerShipComponent>(attackEntity);
    auto victimProps = ECS::GetCoordinator().GetComponent<PropertyComponent>(attackEntity);

    { std::FILE* f = std::fopen("collision.log", "a"); if (f) { std::fprintf(f, "bstate: bullet=%d friendly=%d enemy=%d boss=%d player=%d target=%d\n", bullet ? 1 : 0, bullet ? (int)bullet->friendly : -1, enemy ? 1 : 0, boss ? 1 : 0, player ? 1 : 0, (int)attackEntity); std::fclose(f); } }
    if (!bullet || !victimProps || !victimProps->HasProperty(PropertyType::Health)) return;

    // 只有友方子弹对敌人造成伤害（统一走 EnemyComponent::TakeDamage）
    if ((enemy||boss) && bullet->friendly) {
        { std::FILE* f = std::fopen("collision.log", "a"); if (f) { std::fprintf(f, "hit-enemy: target=%d dmg=%f\n", (int)attackEntity, bullet->damage); std::fclose(f); } }
        if (boss) boss->TakeDamage(bullet->damage);
        else if (enemy) enemy->TakeDamage(bullet->damage);

        // 检查敌人是否死亡
        if (victimProps->GetCurrentValue(PropertyType::Health) <= 0) {
            OnEnemyDefeated(attackEntity);
        }

        // 非穿透子弹在命中后销毁
        if (!bullet->piercing) {
            DestroyBullet(bulletEntity);
        } else {
            // 穿透子弹减少穿透次数
            bullet->pierceCount++;
            if (bullet->pierceCount >= MaxPierceCount) { // 最大穿透次数
                DestroyBullet(bulletEntity);
            }
        }
    }
    else if (player && !bullet->friendly) {
        player->TakeDamage(bullet->damage, bullet->damageType);

        // 非穿透子弹在命中后销毁
        if (!bullet->piercing) {
            DestroyBullet(bulletEntity);
        } else {
            // 穿透子弹减少穿透次数
            bullet->pierceCount++;
            if (bullet->pierceCount >= MaxPierceCount) { // 最大穿透次数
                DestroyBullet(bulletEntity);
            }
        }
    }
}

void CollisionRules::HandlePlayerEnemyCollision(ECS::EntityID playerEntity, ECS::EntityID enemyEntity) {
    auto player = ECS::GetCoordinator().GetComponent<PlayerShipComponent>(playerEntity);
    auto enemy = ECS::GetCoordinator().GetComponent<EnemyComponent>(enemyEntity);

    if (!player || !enemy) return;

    // 玩家受到碰撞伤害
    player->TakeDamage(PlayerCollisionDamage); // 基础碰撞伤害

    // 敌人也受到伤害（统一走 EnemyComponent::TakeDamage）
    auto enemyProps = ECS::GetCoordinator().GetComponent<PropertyComponent>(enemyEntity);
    if (enemyProps && enemyProps->HasProperty(PropertyType::Health)) {
        enemy->TakeDamage(EnemyCollisionDamage); // 敌人受到碰撞伤害
        if (enemyProps->GetCurrentValue(PropertyType::Health) <= 0) {
            OnEnemyDefeated(enemyEntity);
        }
    }
}

void CollisionRules::HandlePickupCollision(ECS::EntityID pickupEntity, ECS::EntityID pickEntity) {
    { std::FILE* f = std::fopen("collision.log", "a"); if (f) { std::fprintf(f, "pickup: %d <- %d\n", (int)pickupEntity, (int)pickEntity); std::fclose(f); } }
    auto pickup = ECS::GetCoordinator().GetComponent<PickupComponent>(pickupEntity);

    if (!pickup) return;

    pickup->Picked(pickEntity);
}

void CollisionRules::OnEnemyDefeated(ECS::EntityID enemyEntity) {
    { std::FILE* f = std::fopen("collision.log", "a"); if (f) { std::fprintf(f, "defeated: %d\n", (int)enemyEntity); std::fclose(f); } }
    auto enemy = ECS::GetCoordinator().GetComponent<EnemyComponent>(enemyEntity);
    auto boss = ECS::GetCoordinator().GetComponent<BossComponent>(enemyEntity);
    auto gameState = std::move(ECS::GetCoordinator().GetSystemManager().GetSystem<GameManagerSystem>()->GetGlobalGameState());

    if ((!enemy && !boss) || !gameState) return;

    if (boss) enemy = std::static_pointer_cast<EnemyComponent>(boss);

    // 增加分数
    gameState->score += enemy->scoreValue;
    gameState->enemiesKilled++;

    // 给玩家经验
    auto players = ECS::GetCoordinator().GetEntitiesWithComponents<PlayerShipComponent, ExperienceComponent>();
    for (auto player : players) {
        if (auto exp = ECS::GetCoordinator().GetComponent<ExperienceComponent>(player)) {
            exp->AddExperience(enemy->scoreValue * ExpScoreRatio); // 经验 = 分数 × 系数
        }
    }

    // 随机掉落物品
    if (std::rand() % 100 < DropChancePercent) { // 掉落概率
        SpawnDrop(enemyEntity);
    }

    // 销毁敌人：DeferDestroy（立即失活 + 帧末统一销毁；BossDefeatedEvent 保留为逻辑通知）
    ECS::GetCoordinator().DeferDestroy(enemyEntity);
    if (boss) {
        eventManager -> Emit<BossDefeatedEvent>(enemyEntity);
    }
}

void CollisionRules::SpawnDrop(ECS::EntityID enemyEntity) {
    { std::FILE* f = std::fopen("collision.log", "a"); if (f) { std::fprintf(f, "drop: %d\n", (int)enemyEntity); std::fclose(f); } }
    auto scene = GetCurrentScene();
    if (!scene) return;

    // 随机选择掉落物类型
    int dropType = std::rand() % 3;

    switch (dropType) {
    case 0: // 生命恢复
        SpawnHealthPickup(enemyEntity);
        break;
    case 1: // 护盾
        SpawnShieldPickup(enemyEntity);
        break;
    case 2: // 能量
        SpawnEnergyPickup(enemyEntity);
        break;
    }
}

void CollisionRules::SpawnHealthPickup(ECS::EntityID enemyEntity) {
    auto scene = GetCurrentScene();
    auto enemy = ECS::GetCoordinator().GetEntity(enemyEntity).lock();
    if (!scene || !enemy) return;

    auto transform = enemy->GetComponent<TransformComponent>();
    if (!transform) return;

    auto position = transform->GetScreenPosition();
    auto pickup = PrefabFactory::Instantiate(scene, "Pickup_Health", position.x, position.y);
    { std::FILE* f = std::fopen("collision.log", "a"); if (f) { std::fprintf(f, "pickup-gen: %d\n", (int)pickup.GetID()); std::fclose(f); } }
    if (auto comp = pickup.GetComponent<PickupComponent>()) comp->value = 20.0f;
}

void CollisionRules::SpawnShieldPickup(ECS::EntityID enemyEntity) {
    auto scene = GetCurrentScene();
    auto enemy = ECS::GetCoordinator().GetEntity(enemyEntity).lock();
    if (!scene || !enemy) return;

    auto transform = enemy->GetComponent<TransformComponent>();
    if (!transform) return;

    auto position = transform->GetScreenPosition();
    auto pickup = PrefabFactory::Instantiate(scene, "Pickup_Shield", position.x, position.y);
    if (auto comp = pickup.GetComponent<PickupComponent>()) comp->value = 20.0f;
}

void CollisionRules::SpawnEnergyPickup(ECS::EntityID enemyEntity) {
    auto scene = GetCurrentScene();
    auto enemy = ECS::GetCoordinator().GetEntity(enemyEntity).lock();
    if (!scene || !enemy) return;

    auto transform = enemy->GetComponent<TransformComponent>();
    if (!transform) return;

    auto position = transform->GetScreenPosition();
    auto pickup = PrefabFactory::Instantiate(scene, "Pickup_Energy", position.x, position.y);
    if (auto comp = pickup.GetComponent<PickupComponent>()) comp->value = 20.0f;
}

void CollisionRules::DestroyBullet(ECS::EntityID bulletEntity) {
    { std::FILE* f = std::fopen("collision.log", "a"); if (f) { std::fprintf(f, "destroy: %d\n", (int)bulletEntity); std::fclose(f); } }
    // 创建爆炸效果
    CreateExplosion(bulletEntity);

    // 销毁子弹：DeferDestroy（立即失活 + 帧末统一销毁）
    ECS::GetCoordinator().DeferDestroy(bulletEntity);
}

void CollisionRules::CreateExplosion(ECS::EntityID entity) {
    auto scene = GetCurrentScene();
    auto entityPtr = ECS::GetCoordinator().GetEntity(entity).lock();
    if (!scene || !entityPtr) return;

    auto transform = entityPtr->GetComponent<TransformComponent>();
    if (!transform) return;

    auto position = transform->GetScreenPosition();
    auto explosion = PrefabFactory::Instantiate(scene, "Explosion", position.x, position.y);
    if (auto comp = explosion.GetComponent<ExplosionComponent>()) {
        comp->duration = EffectLifetime;
        comp->maxDuration = EffectLifetime;
        comp->damage = ExplosionParticleCount;
        comp->growthRate = ExplosionParticleSpeed;
        comp->sprite = explosion.GetComponent<SpriteComponent>();
    }
}

Scene* CollisionRules::GetCurrentScene() {
    return GetGameApplication().GetCurrentScene();
}
