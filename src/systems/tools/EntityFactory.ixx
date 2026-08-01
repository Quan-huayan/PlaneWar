module;

#include "macros.h"

export module StarSurvivor.Systems.Tools.EntityFactory;

import std;
import Utils;
import Framework;
import Framework.Scene;
import Framework.GameObject;
import Framework.ResourceManager;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.PhysicsComponent;
import StarSurvivor.Components.CollisionComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Components.PickupComponent;
import StarSurvivor.Components.ExplosionComponent;

// 实体工厂工具类
export class EntityFactory {
public:
    // 创建敌人实体
    static GameObject CreateEnemy(
        Scene* scene,
        const std::string& name,
        float width,
        float height,
        float x,
        float y,
        EnemyComponent::EnemyType type,
        float health,
        float damage,
        float fireRate,
        int score
    ) {
        // 根据敌人类型确定精灵名称
        std::string spriteName;
        switch (type) {
        case EnemyComponent::EnemyType::Scout:
            spriteName = "ScoutEnemy";
            break;
        case EnemyComponent::EnemyType::Interceptor:
            spriteName = "InterceptorEnemy";
            break;
        case EnemyComponent::EnemyType::Turret:
            spriteName = "TurretEnemy";
            break;
        case EnemyComponent::EnemyType::Destroyer:
            spriteName = "DestroyerEnemy";
            break;
        case EnemyComponent::EnemyType::Carrier:
            spriteName = "CarrierEnemy";
            break;
        case EnemyComponent::EnemyType::Jammer:
            spriteName = "JammerEnemy";
            break;
        default:
            spriteName = "Enemy";
            break;
        }
        
        auto enemy = scene->CreateSprite(name, ColorF::FromRGB(255, 255, 255), width, height);
        
        if (enemy) {
            // 基础组件
            auto enemyTransform = enemy.GetComponent<TransformComponent>();
            auto healthComp = enemy.AddComponent<PropertyComponent>();
            auto weapon = enemy.AddComponent<WeaponComponent>();
            auto physics = enemy.AddComponent<PhysicsComponent>();
            auto collision = enemy.AddComponent<CollisionComponent>();
            auto enemyComp = enemy.AddScriptComponent<EnemyComponent>(type, score);
            auto sprite = enemy.GetComponent<SpriteComponent>();
            
            // 确保加载正确的精灵
            if (sprite) {
                // 使用资源管理器加载精灵
                sprite->SetAsset(spriteName);
            }
            
            // 设置位置
            if (enemyTransform) {
                enemyTransform->SetPosition({x, y});
            }
            
            // 设置属性
            if (healthComp) {
                healthComp->AddProperty(PropertyType::Health, health);
            }
            
            // 设置武器
            if (weapon) {
                weapon->weaponType = WeaponComponent::WeaponType::BasicLaser;
                weapon->damage = damage;
                weapon->fireRate = fireRate;
                weapon->friendly = false;
            }

            // 设置碰撞
            if (collision) {
                collision->shapeType = CollisionComponent::ShapeType::Rectangle;
                if (sprite) {
                    collision->size = sprite->GetSize();
                } else {
                    collision->size = SizeF(width, height);
                }
            }
        }
        
        return enemy;
    }
    
    // 创建精英敌人实体
    static GameObject CreateEliteEnemy(
        Scene* scene,
        float x,
        float y
    ) {
        auto enemy = scene->CreateSprite("EliteEnemy", ColorF::FromRGB(255, 255, 255), 48, 48);
        
        if (enemy) {
            // 基础组件
            auto enemyTransform = enemy.GetComponent<TransformComponent>();
            auto health = enemy.AddComponent<PropertyComponent>();
            auto weapon = enemy.AddComponent<WeaponComponent>();
            auto physics = enemy.AddComponent<PhysicsComponent>();
            auto collision = enemy.AddComponent<CollisionComponent>();
            auto enemyComp = enemy.AddScriptComponent<EnemyComponent>(EnemyComponent::EnemyType::Destroyer, 100);
            auto sprite = enemy.GetComponent<SpriteComponent>();
            
            // 确保加载正确的精灵
            if (sprite) {
                // 使用资源管理器加载精灵
                sprite->SetAsset("EliteEnemy");
            }
            
            // 设置位置
            if (enemyTransform) {
                enemyTransform->SetPosition({x, y});
            }
            
            // 设置敌人属性
            if (enemyComp) {
                enemyComp->moveSpeed = 150.0f;
            }
            
            // 设置健康
            if (health) {
                health->AddProperty(PropertyType::Health, 200.0f);
            }
            
            // 设置武器
            if (weapon) {
                weapon->weaponType = WeaponComponent::WeaponType::SpreadLaser;
                weapon->damage = 15.0f;
                weapon->fireRate = 1.5f;
                weapon->friendly = false;
            }

            // 设置碰撞
            if (collision) {
                collision->shapeType = CollisionComponent::ShapeType::Rectangle;
                if (sprite) {
                    collision->size = sprite->GetSize();
                } else {
                    collision->size = SizeF(48, 48);
                }
            }
        }
        
        return enemy;
    }
    
    // 创建Boss敌人实体
    static GameObject CreateBoss(
        Scene* scene,
        float x,
        float y
    ) {
        auto boss = scene->CreateSprite("Boss", ColorF::FromRGB(255, 255, 255), 100, 100);
        
        if (boss) {
            // 基础组件
            auto bossTransform = boss.GetComponent<TransformComponent>();
            auto health = boss.AddComponent<PropertyComponent>();
            auto weapon = boss.AddComponent<WeaponComponent>();
            auto physics = boss.AddComponent<PhysicsComponent>();
            auto collision = boss.AddComponent<CollisionComponent>();
            auto sprite = boss.GetComponent<SpriteComponent>();
            
            // 确保加载正确的精灵
            if (sprite) {
                // 使用资源管理器加载精灵
                sprite->SetAsset("Boss");
            }
            
            // 设置位置
            if (bossTransform) {
                bossTransform->SetPosition({x, y});
            }
            
            // 设置健康
            if (health) {
                health->AddProperty(PropertyType::Health, 1000.0f, 1000.0f);
            }
            
            // 设置武器
            if (weapon) {
                weapon->weaponType = WeaponComponent::WeaponType::SpreadLaser;
                weapon->damage = 25.0f;
                weapon->fireRate = 1.0f;
                weapon->friendly = false;
            }

            // 设置碰撞
            if (collision) {
                collision->shapeType = CollisionComponent::ShapeType::Rectangle;
                if (sprite) {
                    collision->size = sprite->GetSize();
                } else {
                    collision->size = SizeF(100, 100);
                }
            }
        }
        
        return boss;
    }
    
    // 创建掉落物实体
    static GameObject CreatePickup(
        Scene* scene,
        PickupComponent::PickupType type,
        float value,
        float x,
        float y,
        float width = 16.0f,
        float height = 16.0f
    ) {
        std::string name;
        std::string spriteName;
        
        switch (type) {
        case PickupComponent::PickupType::Health:
            name = "HealthPickup";
            spriteName = "HealthPickup";
            break;
        case PickupComponent::PickupType::Shield:
            name = "ShieldPickup";
            spriteName = "ShieldPickup";
            break;
        case PickupComponent::PickupType::Energy:
            name = "EnergyPickup";
            spriteName = "EnergyPickup";
            break;
        default:
            name = "Pickup";
            spriteName = "Pickup";
            break;
        }
        
        auto pickup = scene->CreateSprite(name, ColorF::FromRGB(255, 255, 255), width, height);
        
        if (pickup) {
            auto pickupTransform = pickup.GetComponent<TransformComponent>();
            auto pickupPhysics = pickup.AddComponent<PhysicsComponent>();
            auto pickupComp = pickup.AddComponent<PickupComponent>();
            auto collision = pickup.AddComponent<CollisionComponent>();
            auto sprite = pickup.GetComponent<SpriteComponent>();
            
            if (sprite) {
                // 使用资源管理器加载精灵
                sprite->SetAsset(spriteName);
            }
            
            if (pickupTransform) {
                pickupTransform->SetPosition({x, y});
            }
            
            if (pickupComp) {
                pickupComp->type = type;
                pickupComp->value = value;
            }
            
            if (collision) {
                collision->shapeType = CollisionComponent::ShapeType::Rectangle;
                collision->size = SizeF(width, height);
            }
        }
        
        return pickup;
    }
    
    // 创建爆炸效果实体
    static GameObject CreateExplosion(
        Scene* scene,
        float x,
        float y,
        float width = 4.0f,
        float height = 4.0f,
        float duration = 0.5f,
        float damage = 10.0f,
        float growthRate = 72.0f
    ) {
        auto explosion = scene->CreateSprite("Explosion", ColorF::FromRGB(255, 255, 255), width, height);
        
        if (explosion) {
            auto explosionTransform = explosion.GetComponent<TransformComponent>();
            auto explosionComp = explosion.AddComponent<ExplosionComponent>();
            auto sprite = explosion.GetComponent<SpriteComponent>();
            
            if (sprite) {
                // 使用资源管理器加载精灵
                sprite->SetAsset("Explosion");
            }
            
            if (explosionTransform) {
                explosionTransform->SetPosition({x, y});
            }
            
            if (explosionComp) {
                explosionComp->sprite = sprite;
                explosionComp->duration = duration;
                explosionComp->damage = damage;
                explosionComp->growthRate = growthRate;
            }
        }
        
        return explosion;
    }
    
    // 预加载敌人资源
    static void PreloadEnemyResources() {
        auto& resourceManager = ResourceManager::GetInstance();
        
        // 创建敌人颜色资源（作为占位符，实际应该加载图片）
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 0, 0), "Enemy");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 100, 0), "EliteEnemy");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 0, 100), "Boss");
        
        // 预加载各种敌人类型的精灵资源
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 0, 0), "ScoutEnemy");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 100, 0), "InterceptorEnemy");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 150, 0), "TurretEnemy");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 200, 0), "DestroyerEnemy");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 0, 100), "CarrierEnemy");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 0, 200), "JammerEnemy");
    }
    
    // 预加载其他资源
    static void PreloadOtherResources() {
        auto& resourceManager = ResourceManager::GetInstance();
        
        // 创建掉落物，爆炸效果，玩家和子弹的颜色资源（作为占位符，实际应该加载图片）
        resourceManager.CreateColorResource(ColorF::FromRGB(0, 255, 0), "HealthPickup");
        resourceManager.CreateColorResource(ColorF::FromRGB(0, 0, 255), "ShieldPickup");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 255, 0), "EnergyPickup");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 165, 0), "Explosion");

        resourceManager.CreateColorResource(ColorF::FromRGB(80, 80, 80), "Player");

        resourceManager.CreateColorResource(ColorF::FromRGB(255, 255, 0), "Laser");
        resourceManager.CreateColorResource(ColorF::FromRGB(60, 255, 60), "SpreadLaser");
        resourceManager.CreateColorResource(ColorF::FromRGB(0, 80, 0), "Missile");
        resourceManager.CreateColorResource(ColorF::FromRGB(200, 200, 80), "PiercingBullet");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 200, 110), "ExploiveBullet");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 130, 0), "HomingBullet");
        resourceManager.CreateColorResource(ColorF::FromRGB(120, 120, 255), "SlowBullet");
        resourceManager.CreateColorResource(ColorF::FromRGB(70, 255, 70), "PoisonBullet");
    }
};
