// BulletFactory.ixx — 子弹创建（外观/基础数值经子弹 Prefab 数据驱动；伤害/速度系数保留调用方语义）
export module StarSurvivor.Systems.Tools.BulletFactory;

import std;

import Logger;
import Utils;
import Framework;
import GameFramework.Scene;
import GameFramework;
import GameFramework.GameObject;
import GameFramework.Components.PhysicsComponent;
import GameFramework.Components.TransformComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Systems.Tools.PrefabFactory;

// 子弹工厂类，用于创建各种类型的子弹（按武器类型从 Prefab 装配）
export class BulletFactory {
public:
    // 根据武器类型创建子弹（Prefab 名映射 + 伤害/速度系数；外观/尺寸/碰撞来自 Prefab 数据）
    static void CreateBulletByWeaponType(
        WeaponComponent::WeaponType weaponType,
        Scene* scene,
        const PointF& position,
        float rotation,
        float damage,
        bool friendly,
        float bulletSpeed = 800.0f
    );
};

void BulletFactory::CreateBulletByWeaponType(
    WeaponComponent::WeaponType weaponType,
    Scene* scene,
    const PointF& position,
    float rotation,
    float damage,
    bool friendly,
    float bulletSpeed
) {
    const char* prefabName = "Bullet_BasicLaser";
    float speedScale = 1.0f;
    float lifetimeOverride = -1.0f;
    switch (weaponType) {
    case WeaponComponent::WeaponType::RapidLaser:
        prefabName = "Bullet_BasicLaser"; speedScale = 1.2f; lifetimeOverride = 1.5f; damage *= 0.8f; break;
    case WeaponComponent::WeaponType::PiercingLaser:
        prefabName = "Bullet_Piercing"; break;
    case WeaponComponent::WeaponType::SpreadLaser:
        prefabName = "Bullet_SpreadLaser"; lifetimeOverride = 1.5f; break;
    case WeaponComponent::WeaponType::Missile:
        prefabName = "Bullet_Missile"; speedScale = 0.75f; break;
    case WeaponComponent::WeaponType::Beam:
        prefabName = "Bullet_BasicLaser"; speedScale = 1.5f; lifetimeOverride = 0.5f; damage *= 1.5f; break;
    case WeaponComponent::WeaponType::ExplosiveLaser:
        prefabName = "Bullet_Explosive"; damage *= 1.2f; break;
    case WeaponComponent::WeaponType::HomingLaser:
        prefabName = "Bullet_Homing"; break;
    case WeaponComponent::WeaponType::SlowLaser:
        prefabName = "Bullet_Slow"; damage *= 0.9f; break;
    case WeaponComponent::WeaponType::PoisonLaser:
        prefabName = "Bullet_Poison"; damage *= 0.8f; break;
    default:
        break;
    }

    // 从 Prefab 装配（Sprite/Physics/Collision/Bullet 组件全部数据驱动）
    auto bullet = PrefabFactory::Instantiate(scene, prefabName, position.x, position.y);
    if (!bullet) return;

    if (auto transform = bullet.GetComponent<TransformComponent>()) {
        transform->rotation = rotation;
    }
    if (auto physics = bullet.GetComponent<PhysicsComponent>()) {
        float rad = rotation * 3.14159f / 180.0f;
        physics->SetVelocity(std::cos(rad) * bulletSpeed * speedScale, std::sin(rad) * bulletSpeed * speedScale);
    }
    // 覆盖战斗数值（Missile 继承 Bullet，经派生遍历统一处理）
    auto bulletComps = ECS::GetCoordinator().GetAllDerivedComponents<BulletComponent>(bullet.GetID());
    for (auto& comp : bulletComps) {
        comp->damage = damage;
        comp->friendly = friendly;
        if (lifetimeOverride > 0) comp->lifetime = lifetimeOverride;
    }
    // Homing 子弹的追踪组件（TrackBullet）由 Bullet_Homing prefab 组件清单装配，
    // 追踪范围/转向速度数据驱动（Bullet_Homing.prefab.json）
}
