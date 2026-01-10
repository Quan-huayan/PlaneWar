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
    
    // 使用BulletFactory创建子弹
    BulletFactory::CreateBulletByWeaponType(
        weaponType,
        GetCurrentScene(),
        position,
        rotation,
        damage,
        friendly,
        bulletSpeed
    );
    
    if (ammo > 0) --ammo;
}

inline Scene* WeaponComponent::GetCurrentScene() const { return GetGameFramework().GetCurrentScene(); }
