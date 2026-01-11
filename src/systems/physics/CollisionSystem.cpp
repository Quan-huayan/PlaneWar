// CollisionSystem.cpp
module;

#include "../../pch.h"

#ifdef COLLISION_LOG
#define COLLISION_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define COLLISION_LOG_TRACE(msg)
#endif

module StarSurvivor.Systems.CollisionSystem;

import <chrono>;
import Logger;
import Utils;
import Framework.GameObject;
import GameFramework;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Components.CollisionComponent;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.ExplosionComponent;
import StarSurvivor.Components.PickupComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Components.ExperienceComponent;

// 碰撞处理系统
void CollisionSystem::Initialize() {
    RequireComponent<CollisionComponent>();
    RequireComponent<TransformComponent>();
    eventManager->Subscribe<CollisionEvent>(
        [this](auto entity, auto event){
            this->HandleCollision(entity,event);
        });
}

void CollisionSystem::Update(float deltaTime) {
    LOG_TIME_START(COLLISION);
    // 获取所有碰撞体
    auto entities_set = GetEntities();
    
    // 并行构建AABB列表
    auto write_mutex = std::make_shared<std::mutex>();

    std::vector<Entry> entries(entities_set.size());
    std::atomic<size_t> current_index(0);            // 原子计数器
    
    std::for_each(std::execution::par_unseq, 
                    entities_set.begin(), entities_set.end(),
                    [&current_index, &entries, write_mutex](auto id) {
        auto collider = ECS::GetCoordinator().GetComponent<CollisionComponent>(id);
        auto transform = ECS::GetCoordinator().GetComponent<TransformComponent>(id);
        if (!collider || !transform) return;

        collider->transform = transform.get();
        RectF r = collider->GetWorldRect();
        
        Entry entry{id, r.left, r.right, r.top, r.bottom};
        
        size_t idx = current_index.fetch_add(1, std::memory_order_relaxed);
        entries[idx] = std::move(entry);
    });

    entries.resize(current_index);

    if (entries.empty()) return;

    // 并行排序
    std::sort(std::execution::par_unseq, entries.begin(), entries.end(),
                [](const Entry& a, const Entry& b) { return a.minX < b.minX; });

    // 根据规模选择算法
    size_t entity_count = entries.size();
    
    if (entity_count < 60) {
        // 小规模：串行检测
        // 网格优化太强：同样数量(100)从3ms干到0.8ms
        for (size_t i = 0; i < entries.size(); ++i) {
            const auto& a = entries[i];
            for (size_t j = i + 1; j < entries.size(); ++j) {
                const auto& b = entries[j];
                if (b.minX > a.maxX) break;
                
                if (b.minY <= a.maxY && b.maxY >= a.minY) {
                    CheckCollision(a.id, b.id);
                }
            }
        } 
    } else {
        // 大规模：空间分区+并行检测
        const size_t n = entries.size();
    
        // 1. 计算空间范围
        float minX = std::numeric_limits<float>::max();
        float maxX = std::numeric_limits<float>::lowest();
        float minY = std::numeric_limits<float>::max();
        float maxY = std::numeric_limits<float>::lowest();
        
        // 并行计算边界
        std::for_each(std::execution::par_unseq, entries.begin(), entries.end(),
                    [&minX, &maxX, &minY, &maxY](const Entry& e) {
            minX = std::min(minX, e.minX);
            maxX = std::max(maxX, e.maxX);
            minY = std::min(minY, e.minY);
            maxY = std::max(maxY, e.maxY);
        });
        
        // 2. 动态确定网格大小（基于实体密度）
        constexpr float TARGET_CELL_SIZE = 100.0f; // 每个网格目标大小
        float worldWidth = maxX - minX;
        float worldHeight = maxY - minY;
        
        int gridX = std::max(1, static_cast<int>(worldWidth / TARGET_CELL_SIZE));
        int gridY = std::max(1, static_cast<int>(worldHeight / TARGET_CELL_SIZE));
        gridX = std::min(gridX, 32); // 限制最大网格数
        gridY = std::min(gridY, 32);
        
        int gridCells = gridX * gridY;
        std::vector<std::vector<Entry>> grid(gridCells);
        
        float cellWidth = worldWidth / gridX;
        float cellHeight = worldHeight / gridY;
        
        // 3. 并行分配实体到网格
        auto grid_mutex = std::make_shared<std::vector<std::mutex>>(gridCells);
        
        std::for_each(std::execution::par_unseq, entries.begin(), entries.end(),
                    [&](const Entry& e) {
            // 计算实体跨越的网格范围
            int startX = std::max(0, static_cast<int>((e.minX - minX) / cellWidth));
            int endX = std::min(gridX - 1, static_cast<int>((e.maxX - minX) / cellWidth));
            int startY = std::max(0, static_cast<int>((e.minY - minY) / cellHeight));
            int endY = std::min(gridY - 1, static_cast<int>((e.maxY - minY) / cellHeight));
            
            for (int x = startX; x <= endX; ++x) {
                for (int y = startY; y <= endY; ++y) {
                    int index = x + y * gridX;
                    std::scoped_lock lock((*grid_mutex)[index]);
                    grid[index].push_back(e);
                }
            }
        });
        
        // 4. 并行检测每个网格内的碰撞
        std::vector<std::future<void>> grid_futures;
        
        for (int i = 0; i < gridCells; ++i) {
            grid_futures.push_back(std::async(std::launch::async,
                [this, &grid, i]() {
                    auto& cell_entries = grid[i];
                    if (cell_entries.size() <= 1) return;
                    
                    // 对小网格使用串行检测
                    for (size_t i = 0; i < cell_entries.size(); ++i) {
                        for (size_t j = i + 1; j < cell_entries.size(); ++j) {
                            const auto& a = cell_entries[i];
                            const auto& b = cell_entries[j];
                            
                            // 快速AABB检测
                            if (b.minX <= a.maxX && b.maxX >= a.minX &&
                                b.minY <= a.maxY && b.maxY >= a.minY) {
                                CheckCollision(a.id, b.id);
                            }
                        }
                    }
                }
            ));
        }
        
        // 5. 并行检测相邻网格间的碰撞
        std::vector<std::future<void>> neighbor_futures;
        
        // 只检测每个网格与右侧和下侧邻居的碰撞
        for (int y = 0; y < gridY; ++y) {
            for (int x = 0; x < gridX; ++x) {
                int current = x + y * gridX;
                
                // 检测右侧邻居
                if (x + 1 < gridX) {
                    int right = (x + 1) + y * gridX;
                    neighbor_futures.push_back(std::async(std::launch::async,
                        [this, &grid, current, right]() {
                            CheckGridPairs(grid[current], grid[right]);
                        }
                    ));
                }
                
                // 检测下侧邻居
                if (y + 1 < gridY) {
                    int down = x + (y + 1) * gridX;
                    neighbor_futures.push_back(std::async(std::launch::async,
                        [this, &grid, current, down]() {
                            CheckGridPairs(grid[current], grid[down]);
                        }
                    ));
                }
                
                // 检测右下角邻居（对角线）
                if (x + 1 < gridX && y + 1 < gridY) {
                    int downRight = (x + 1) + (y + 1) * gridX;
                    neighbor_futures.push_back(std::async(std::launch::async,
                        [this, &grid, current, downRight]() {
                            CheckGridPairs(grid[current], grid[downRight]);
                        }
                    ));
                }
            }
        }
        
        // 等待所有检测完成
        for (auto& f : grid_futures) f.wait();
        for (auto& f : neighbor_futures) f.wait();
    }
    
    LOG_TIME_END(COLLISION, "Collsion Update.");
}


void CollisionSystem::CheckCollision(ECS::EntityID entity1, ECS::EntityID entity2) {
    auto collider1 = ECS::GetCoordinator().GetComponent<CollisionComponent>(entity1);
    auto collider2 = ECS::GetCoordinator().GetComponent<CollisionComponent>(entity2);
    
    if (!collider1 || !collider2) return;
    
    // 更新变换指针
    auto transform1 = ECS::GetCoordinator().GetComponent<TransformComponent>(entity1);
    auto transform2 = ECS::GetCoordinator().GetComponent<TransformComponent>(entity2);
    
    if (!transform1 || !transform2) return;
    
    collider1->transform = transform1.get();
    collider2->transform = transform2.get();
    
    if (collider1->CheckCollision(*collider2)) {
        eventManager->Emit<CollisionEvent>(entity1, entity2, collider1, collider2);
    }
}

// CollisionEvent 的 Handler
void CollisionSystem::HandleCollision(ECS::EntityID entity, std::shared_ptr<CollisionEvent> event)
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

void CollisionSystem::HandleBulletCollision(ECS::EntityID bulletEntity, ECS::EntityID attackEntity) {
    auto bullet = ECS::GetCoordinator().GetComponent<BulletComponent>(bulletEntity);
    auto enemy = ECS::GetCoordinator().GetComponent<EnemyComponent>(attackEntity);
    auto player = ECS::GetCoordinator().GetComponent<PlayerShipComponent>(attackEntity);
    auto victimProps = ECS::GetCoordinator().GetComponent<PropertyComponent>(attackEntity);
    
    if (!bullet || !victimProps || !victimProps->HasProperty(PropertyType::Health)) return;
    
    // 只有友方子弹对敌人造成伤害
    if (enemy && bullet->friendly) {
        victimProps->ModifyCurrentValue(PropertyType::Health, -bullet->damage);
        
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
            if (bullet->pierceCount >= 3) { // 最大穿透3次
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
            if (bullet->pierceCount >= 3) { // 最大穿透3次
                DestroyBullet(bulletEntity);
            }
        }
    }
}

void CollisionSystem::HandlePlayerEnemyCollision(ECS::EntityID playerEntity, ECS::EntityID enemyEntity) {
    auto player = ECS::GetCoordinator().GetComponent<PlayerShipComponent>(playerEntity);
    auto enemy = ECS::GetCoordinator().GetComponent<EnemyComponent>(enemyEntity);
    
    if (!player || !enemy) return;
    
    // 玩家受到碰撞伤害
    player->TakeDamage(10); // 基础碰撞伤害
    
    // 敌人也受到伤害（可选）
    auto enemyProps = ECS::GetCoordinator().GetComponent<PropertyComponent>(enemyEntity);
    if (enemyProps && enemyProps->HasProperty(PropertyType::Health)) {
        enemyProps->ModifyCurrentValue(PropertyType::Health, -20); // 敌人受到碰撞伤害
        if (enemyProps->GetCurrentValue(PropertyType::Health) <= 0) {
            OnEnemyDefeated(enemyEntity);
        }
    }
}

void CollisionSystem::HandlePickupCollision(ECS::EntityID pickupEntity, ECS::EntityID pickEntity) {
    auto pickup = ECS::GetCoordinator().GetComponent<PickupComponent>(pickupEntity);
    
    if (!pickup) return;
    
    pickup->Picked(pickEntity);
}

void CollisionSystem::OnEnemyDefeated(ECS::EntityID enemyEntity) {
    auto enemy = ECS::GetCoordinator().GetComponent<EnemyComponent>(enemyEntity);
    auto gameState = std::move(ECS::GetCoordinator().GetSystemManager().GetSystem<GameManagerSystem>()->GetGlobalGameState());
    
    if (!enemy || !gameState) return;
    
    // 增加分数
    gameState->score += enemy->scoreValue;
    gameState->enemiesKilled++;
    
    // 给玩家经验
    auto players = ECS::GetCoordinator().GetEntitiesWithComponents<PlayerShipComponent, ExperienceComponent>();
    for (auto player : players) {
        if (auto exp = ECS::GetCoordinator().GetComponent<ExperienceComponent>(player)) {
            exp->AddExperience(enemy->scoreValue * 0.5f); // 一半分数转为经验
        }
    }
    
    // 随机掉落物品
    if (rand() % 100 < 30) { // 30%几率掉落
        SpawnDrop(enemyEntity);
    }
    
    // 销毁敌人:使用事件
    eventManager -> Emit<EntityDestroyedEvent>(enemyEntity);
}

void CollisionSystem::SpawnDrop(ECS::EntityID enemyEntity) {
    auto scene = GetCurrentScene();
    if (!scene) return;
    
    // 随机选择掉落物类型
    int dropType = rand() % 3;
    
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

void CollisionSystem::SpawnHealthPickup(ECS::EntityID enemyEntity) {
    auto scene = GetCurrentScene();
    auto enemy = ECS::GetCoordinator().GetEntity(enemyEntity).lock();
    if (!scene || !enemy) return;
    
    auto transform = enemy->GetComponent<TransformComponent>();
    if (!transform) return;
    
    auto pickup = scene->CreateSprite("HealthPickup", 
        ColorF::FromRGB(255, 255, 255), 16, 16);
    
    if (pickup) {
        auto pickupTransform = pickup.GetComponent<TransformComponent>();
        auto pickupPhysics = pickup.AddComponent<PhysicsComponent>();
        auto pickupComp = pickup.AddComponent<PickupComponent>();
        auto collision = pickup.AddComponent<CollisionComponent>();
        auto sprite = pickup.GetComponent<SpriteComponent>();
        
        if (sprite) {
            // 使用资源管理器加载精灵
            sprite->SetAsset("HealthPickup");
        }
        
        if (pickupTransform) {
            pickupTransform->SetPosition(transform->GetScreenPosition());
        }
        
        if (pickupComp) {
            pickupComp->type = PickupComponent::PickupType::Health;
            pickupComp->value = 20.0f;
        }
        
        if (collision) {
            collision->shapeType = CollisionComponent::ShapeType::Rectangle;
            collision->size = SizeF(16,16);
        }
    }
}

void CollisionSystem::SpawnShieldPickup(ECS::EntityID enemyEntity) {
    auto scene = GetCurrentScene();
    auto enemy = ECS::GetCoordinator().GetEntity(enemyEntity).lock();
    if (!scene || !enemy) return;
    
    auto transform = enemy->GetComponent<TransformComponent>();
    if (!transform) return;
    
    auto pickup = scene->CreateSprite("ShieldPickup", 
        ColorF::FromRGB(255, 255, 255), 16, 16);
    
    if (pickup) {
        auto pickupTransform = pickup.GetComponent<TransformComponent>();
        auto pickupPhysics = pickup.AddComponent<PhysicsComponent>();
        auto pickupComp = pickup.AddComponent<PickupComponent>();
        auto collision = pickup.AddComponent<CollisionComponent>();
        auto sprite = pickup.GetComponent<SpriteComponent>();
        
        if (sprite) {
            // 使用资源管理器加载精灵
            sprite->SetAsset("ShieldPickup");
        }
        
        if (pickupTransform) {
            pickupTransform->SetPosition(transform->GetScreenPosition());
        }
        
        if (pickupComp) {
            pickupComp->type = PickupComponent::PickupType::Shield;
            pickupComp->value = 20.0f;
        }

        if (collision) {
            collision->shapeType = CollisionComponent::ShapeType::Rectangle;
            collision->size = SizeF(16,16);
        }
    }
}

void CollisionSystem::SpawnEnergyPickup(ECS::EntityID enemyEntity) {
    auto scene = GetCurrentScene();
    auto enemy = ECS::GetCoordinator().GetEntity(enemyEntity).lock();
    if (!scene || !enemy) return;
    
    auto transform = enemy->GetComponent<TransformComponent>();
    if (!transform) return;
    
    auto pickup = scene->CreateSprite("EnergyPickup", 
        ColorF::FromRGB(255, 255, 255), 16, 16);
    
    if (pickup) {
        auto pickupTransform = pickup.GetComponent<TransformComponent>();
        auto pickupPhysics = pickup.AddComponent<PhysicsComponent>();
        auto pickupComp = pickup.AddComponent<PickupComponent>();
        auto collision = pickup.AddComponent<CollisionComponent>();
        auto sprite = pickup.GetComponent<SpriteComponent>();
        
        if (sprite) {
            // 使用资源管理器加载精灵
            sprite->SetAsset("EnergyPickup");
        }
        
        if (pickupTransform) {
            pickupTransform->SetPosition(transform->GetScreenPosition());
        }
        
        if (pickupComp) {
            pickupComp->type = PickupComponent::PickupType::Energy;
            pickupComp->value = 20.0f;
        }

        if (collision) {
            collision->shapeType = CollisionComponent::ShapeType::Rectangle;
            collision->size = SizeF(16,16);
        }
    }
}

void CollisionSystem::DestroyBullet(ECS::EntityID bulletEntity) {
    // 创建爆炸效果
    CreateExplosion(bulletEntity);
    
    // 销毁子弹
    ECS::GetCoordinator().DestroyEntity(bulletEntity);
}

void CollisionSystem::CreateExplosion(ECS::EntityID entity) {
    auto scene = GetCurrentScene();
    auto entityPtr = ECS::GetCoordinator().GetEntity(entity).lock();
    if (!scene || !entityPtr) return;
    
    auto transform = entityPtr->GetComponent<TransformComponent>();
    if (!transform) return;
    
    auto explosion = scene->CreateSprite("Explosion", 
        ColorF::FromRGB(255, 255, 255), 4, 4);
    
    if (explosion) {
        auto explosionTransform = explosion.GetComponent<TransformComponent>();
        auto explosionComp = explosion.AddComponent<ExplosionComponent>();
        auto sprite = explosion.GetComponent<SpriteComponent>();
        
        if (sprite) {
            // 使用资源管理器加载精灵
            sprite->SetAsset("Explosion");
        }
        
        if (explosionTransform) {
            explosionTransform->SetPosition(transform->GetScreenPosition());
        }
        
        if (explosionComp) {
            explosionComp->sprite = sprite;
            explosionComp->duration = 0.5f;
            explosionComp->damage = 10.0f;
            explosionComp->growthRate = 72.0f;
        }
    }
}

// 检测两个网格间的碰撞对
void CollisionSystem::CheckGridPairs(const std::vector<Entry>& gridA, const std::vector<Entry>& gridB) {
    if (gridA.empty() || gridB.empty()) return;
    
    // 对小网格使用双层循环
    for (const auto& a : gridA) {
        for (const auto& b : gridB) {
            // 快速AABB检测
            if (b.minX <= a.maxX && b.maxX >= a.minX &&
                b.minY <= a.maxY && b.maxY >= a.minY) {
                CheckCollision(a.id, b.id);
            }
        }
    }
}

Scene* CollisionSystem::GetCurrentScene() {
    return GetGameFramework().GetCurrentScene();
}