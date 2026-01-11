module;

#include "../../pch.h"

export module StarSurvivor.Systems.Tools.EntityFactory;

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

// 实体工厂工具类
export class EntityFactory {
public:
    // 创建敌人实体
    static GameObject CreateEnemy(
        Scene* scene,
        const std::string& name,
        const std::string& spriteName,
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
        auto enemy = scene->CreateSprite(name, ColorF::FromRGB(255, 255, 255), width, height);
        
        if (enemy) {
            auto enemyTransform = enemy.GetComponent<TransformComponent>();
            auto healthComp = enemy.AddComponent<PropertyComponent>();
            auto weapon = enemy.AddComponent<WeaponComponent>();
            auto physics = enemy.AddComponent<PhysicsComponent>();
            auto collision = enemy.AddComponent<CollisionComponent>();
            auto enemyComp = enemy.AddScriptComponent<EnemyComponent>(type, score);
            auto sprite = enemy.GetComponent<SpriteComponent>();
            
            if (sprite) {
                // 使用资源管理器加载精灵
                sprite->SetAsset(spriteName);
            }
            
            if (enemyTransform) {
                enemyTransform->SetPosition({x, y});
            }
            
            if (healthComp) {
                healthComp->AddProperty(PropertyType::Health, health);
            }
            
            if (weapon) {
                weapon->weaponType = WeaponComponent::WeaponType::BasicLaser;
                weapon->damage = damage;
                weapon->fireRate = fireRate;
                weapon->friendly = false;
            }

            if (collision) {
                collision->shapeType = CollisionComponent::ShapeType::Rectangle;
                if (sprite) {
                    collision->size = sprite->GetSize();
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
            auto enemyTransform = enemy.GetComponent<TransformComponent>();
            auto health = enemy.AddComponent<PropertyComponent>();
            auto weapon = enemy.AddComponent<WeaponComponent>();
            auto physics = enemy.AddComponent<PhysicsComponent>();
            auto collision = enemy.AddComponent<CollisionComponent>();
            auto enemyComp = enemy.AddScriptComponent<EnemyComponent>(EnemyComponent::EnemyType::Destroyer, 100);
            auto sprite = enemy.GetComponent<SpriteComponent>();
            
            if (sprite) {
                // 使用资源管理器加载精灵
                sprite->SetAsset("EliteEnemy");
            }
            
            if (enemyTransform) {
                enemyTransform->SetPosition({x, y});
            }
            
            if (enemyComp) {
                enemyComp->moveSpeed = 150.0f;
            }
            
            if (health) {
                health->AddProperty(PropertyType::Health, 200.0f);
            }
            
            if (weapon) {
                weapon->weaponType = WeaponComponent::WeaponType::SpreadLaser;
                weapon->damage = 15.0f;
                weapon->fireRate = 1.5f;
                weapon->friendly = false;
            }

            if (collision) {
                collision->shapeType = CollisionComponent::ShapeType::Rectangle;
                if (sprite) {
                    collision->size = sprite->GetSize();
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
            auto bossTransform = boss.GetComponent<TransformComponent>();
            auto health = boss.AddComponent<PropertyComponent>();
            auto weapon = boss.AddComponent<WeaponComponent>();
            auto physics = boss.AddComponent<PhysicsComponent>();
            auto collision = boss.AddComponent<CollisionComponent>();
            auto sprite = boss.GetComponent<SpriteComponent>();
            
            if (sprite) {
                // 使用资源管理器加载精灵
                sprite->SetAsset("Boss");
            }
            
            if (bossTransform) {
                bossTransform->SetPosition({x, y});
            }
            
            if (health) {
                health->AddProperty(PropertyType::Health, 1000.0f);
            }
            
            if (weapon) {
                weapon->weaponType = WeaponComponent::WeaponType::SpreadLaser;
                weapon->damage = 25.0f;
                weapon->fireRate = 1.0f;
                weapon->friendly = false;
            }

            if (collision) {
                collision->shapeType = CollisionComponent::ShapeType::Rectangle;
                collision->size = SizeF(100, 100);
            }
        }
        
        return boss;
    }
    
    // 预加载敌人资源
    static void PreloadEnemyResources() {
        auto& resourceManager = ResourceManager::GetInstance();
        
        // 创建敌人颜色资源（作为占位符，实际应该加载图片）
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 0, 0), "Enemy");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 100, 0), "EliteEnemy");
        resourceManager.CreateColorResource(ColorF::FromRGB(255, 0, 100), "Boss");
    }
};
