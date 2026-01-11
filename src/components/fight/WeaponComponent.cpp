// WeaponComponent.cpp
module;

#include "../../pch.h"

#ifdef WEAPON_LOG
#define WEAPON_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define WEAPON_LOG_TRACE(msg)
#endif

module StarSurvivor.Components.WeaponComponent;

// WeaponComponent definitions

import Logger;
import GameFramework;
import StarSurvivor.Systems.Tools.BulletFactory;

// 出于性能考虑，请开火前自行检查CanShoot()
void WeaponComponent::Shoot(const PointF& position, float rotation) {
    //if (!CanShoot()) return; // 不必要的检查
    cooldown = 1.0f / fireRate;
    
    // 根据不同的发射模式发射子弹
    switch (fireMode) {
    case FireMode::Single:
        // 单发模式
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation,
            damage,
            friendly,
            bulletSpeed
        );
        break;
    case FireMode::Triple:
        // 三发模式
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation,
            damage * 0.8f,
            friendly,
            bulletSpeed
        );
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation - spreadAngle * spreadMultiplier,
            damage * 0.8f,
            friendly,
            bulletSpeed
        );
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation + spreadAngle * spreadMultiplier,
            damage * 0.8f,
            friendly,
            bulletSpeed
        );
        break;
    case FireMode::Spread:
        // 散弹模式
        for (int i = -2; i <= 2; ++i) {
            if (i == 0) continue; // 跳过中间，避免与Triple模式重复
            BulletFactory::CreateBulletByWeaponType(
                weaponType,
                GetCurrentScene(),
                position,
                rotation + i * spreadAngle * 0.7f * spreadMultiplier,
                damage * 0.6f,
                friendly,
                bulletSpeed
            );
        }
        break;
    case FireMode::Double:
        // 双发模式
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation - spreadAngle * 0.5f * spreadMultiplier,
            damage * 0.9f,
            friendly,
            bulletSpeed
        );
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation + spreadAngle * 0.5f * spreadMultiplier,
            damage * 0.9f,
            friendly,
            bulletSpeed
        );
        break;
    case FireMode::Quad:
        // 四发模式
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation,
            damage * 0.7f,
            friendly,
            bulletSpeed
        );
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation - 90.0f,
            damage * 0.7f,
            friendly,
            bulletSpeed
        );
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation + 90.0f,
            damage * 0.7f,
            friendly,
            bulletSpeed
        );
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation + 180.0f,
            damage * 0.7f,
            friendly,
            bulletSpeed
        );
        break;
    case FireMode::Octo:
        // 八发模式
        for (int i = 0; i < 8; ++i) {
            float angle = rotation + i * 45.0f;
            BulletFactory::CreateBulletByWeaponType(
                weaponType,
                GetCurrentScene(),
                position,
                angle,
                damage * 0.5f,
                friendly,
                bulletSpeed
            );
        }
        break;
    default:
        // 默认单发模式
        BulletFactory::CreateBulletByWeaponType(
            weaponType,
            GetCurrentScene(),
            position,
            rotation,
            damage,
            friendly,
            bulletSpeed
        );
        break;
    }
    
    if (ammo > 0) --ammo;
}

inline Scene* WeaponComponent::GetCurrentScene() const { return GetGameFramework().GetCurrentScene(); }
