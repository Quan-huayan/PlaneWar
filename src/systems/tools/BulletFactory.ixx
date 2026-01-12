// BulletFactory.ixx
export module StarSurvivor.Systems.Tools.BulletFactory;

import <string>;
import Logger;
import Utils;
import Framework;
import Framework.Scene;
import GameFramework;
import Framework.GameObject;
import StarSurvivor.Components.TrackBulletComponent;
import StarSurvivor.Components.PhysicsComponent;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.CollisionComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.MissileComponent;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Components.WeaponComponent;

// 子弹工厂类，用于创建各种类型的子弹
export class BulletFactory {
public:
    // 创建基础激光子弹
    static GameObject CreateBasicLaser(
        Scene* scene,
        const PointF& position,
        float rotation,
        float damage,
        bool friendly,
        float bulletSpeed = 800.0f,
        float lifetime = 2.0f
    );
    
    // 创建散弹激光子弹
    static void CreateSpreadLaser(
        Scene* scene,
        const PointF& position,
        float rotation,
        float damage,
        bool friendly,
        float bulletSpeed = 800.0f,
        float lifetime = 1.5f
    );
    
    // 创建导弹
    static GameObject CreateMissile(
        Scene* scene,
        const PointF& position,
        float rotation,
        float damage,
        bool friendly,
        float missileSpeed = 600.0f
    );
    
    // 创建穿透子弹
    static GameObject CreatePiercingBullet(
        Scene* scene,
        const PointF& position,
        float rotation,
        float damage,
        bool friendly,
        float bulletSpeed = 800.0f,
        float lifetime = 2.0f
    );
    
    // 创建爆炸子弹
    static GameObject CreateExplosiveBullet(
        Scene* scene,
        const PointF& position,
        float rotation,
        float damage,
        bool friendly,
        float bulletSpeed = 800.0f,
        float lifetime = 2.0f
    );
    
    // 创建追踪子弹
    static GameObject CreateHomingBullet(
        Scene* scene,
        const PointF& position,
        float rotation,
        float damage,
        bool friendly,
        float bulletSpeed = 800.0f,
        float lifetime = 2.0f
    );
    
    // 创建减速子弹
    static GameObject CreateSlowBullet(
        Scene* scene,
        const PointF& position,
        float rotation,
        float damage,
        bool friendly,
        float bulletSpeed = 800.0f,
        float lifetime = 2.0f
    );
    
    // 创建毒子弹
    static GameObject CreatePoisonBullet(
        Scene* scene,
        const PointF& position,
        float rotation,
        float damage,
        bool friendly,
        float bulletSpeed = 800.0f,
        float lifetime = 2.0f
    );
    
    // 根据武器类型创建子弹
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

GameObject BulletFactory::CreateBasicLaser(
    Scene* scene,
    const PointF& position,
    float rotation,
    float damage,
    bool friendly,
    float bulletSpeed,
    float lifetime
) {
    if (!scene) return GameObject{0};
    
    auto bullet = scene->CreateSprite("Laser", ColorF::FromRGB(255, 255, 255), 20, 5);
    if (!bullet) return GameObject{0};
    
    auto bulletTransform = bullet.GetComponent<TransformComponent>();
    auto bulletPhysics = bullet.AddComponent<PhysicsComponent>();
    auto bulletComp = bullet.AddComponent<BulletComponent>();
    auto bulletCollision = bullet.AddComponent<CollisionComponent>();
    auto sprite = bullet.GetComponent<SpriteComponent>();
    
    if (sprite) {
        // 使用资源管理器加载精灵
        sprite->SetAsset("Laser");
    }
    
    if (!bulletTransform || !bulletPhysics || !bulletComp || !bulletCollision) {
        // 如果组件创建失败，销毁实体
        ECS::GetCoordinator().DestroyEntity(bullet);
        return GameObject{0};
    }
    
    // 设置子弹属性
    bulletTransform->SetPosition(position);
    bulletTransform->rotation = rotation;
    
    float rad = rotation * 3.14159f / 180.0f;
    bulletPhysics->SetVelocity(cos(rad) * bulletSpeed, sin(rad) * bulletSpeed);
    bulletPhysics->drag = 0.0f; // 没有阻力
    
    bulletComp->damage = damage;
    bulletComp->friendly = friendly;
    bulletComp->lifetime = lifetime;
    
    bulletCollision->shapeType = CollisionComponent::ShapeType::Rectangle;
    bulletCollision->size = SizeF(20, 5);
    
    return bullet;
}

void BulletFactory::CreateSpreadLaser(
    Scene* scene,
    const PointF& position,
    float rotation,
    float damage,
    bool friendly,
    float bulletSpeed,
    float lifetime
) {
    if (!scene) return;
    
    for (int i = -1; i <= 1; ++i) {
        float angle = rotation + (i * 15.0f);
        auto bullet = scene->CreateSprite("SpreadLaser", ColorF::FromRGB(255, 255, 255), 5, 15);
        if (!bullet) continue;
        
        auto bulletTransform = bullet.GetComponent<TransformComponent>();
        auto bulletPhysics = bullet.AddComponent<PhysicsComponent>();
        auto bulletComp = bullet.AddComponent<BulletComponent>();
        auto bulletCollision = bullet.AddComponent<CollisionComponent>();
        auto sprite = bullet.GetComponent<SpriteComponent>();
        
        if (sprite) {
            // 使用资源管理器加载精灵
            sprite->SetAsset("SpreadLaser");
        }
        
        if (!bulletTransform || !bulletPhysics || !bulletComp || !bulletCollision) {
            ECS::GetCoordinator().DestroyEntity(bullet);
            continue;
        }
        
        // 设置子弹属性
        bulletTransform->SetPosition(position);
        bulletTransform->rotation = angle;
        
        float rad = angle * 3.14159f / 180.0f;
        bulletPhysics->SetVelocity(cos(rad) * bulletSpeed, sin(rad) * bulletSpeed);
        bulletPhysics->drag = 0.0f;
        
        bulletComp->damage = damage * 0.7f;
        bulletComp->friendly = friendly;
        bulletComp->lifetime = lifetime;
        
        bulletCollision->shapeType = CollisionComponent::ShapeType::Rectangle;
        bulletCollision->size = SizeF(5, 15);
    }
}

GameObject BulletFactory::CreateMissile(
    Scene* scene,
    const PointF& position,
    float rotation,
    float damage,
    bool friendly,
    float missileSpeed
) {
    if (!scene) return GameObject{0};
    
    auto missile = scene->CreateSprite("Missile", ColorF::FromRGB(255, 255, 255), 8, 25);
    if (!missile) return GameObject{0};
    
    auto missileTransform = missile.GetComponent<TransformComponent>();
    auto missilePhysics = missile.AddComponent<PhysicsComponent>();
    auto missileComp = missile.AddComponent<MissileComponent>();
    auto missileCollision = missile.AddComponent<CollisionComponent>();
    auto sprite = missile.GetComponent<SpriteComponent>();
    
    if (sprite) {
        // 使用资源管理器加载精灵
        sprite->SetAsset("Missile");
    }
    
    if (!missileTransform || !missilePhysics || !missileComp || !missileCollision) {
        ECS::GetCoordinator().DestroyEntity(missile);
        return GameObject{0};
    }
    
    // 设置导弹属性
    missileTransform->SetPosition(position);
    missileTransform->rotation = rotation;
    
    float rad = rotation * 3.14159f / 180.0f;
    missilePhysics->SetVelocity(cos(rad) * missileSpeed, sin(rad) * missileSpeed);
    missilePhysics->drag = 0.0f;
    
    missileComp->damage = damage * 2.0f;
    missileComp->friendly = friendly;
    missileComp->homing = true;
    missileComp->explosionRadius = 50.0f;
    
    missileCollision->shapeType = CollisionComponent::ShapeType::Rectangle;
    missileCollision->size = SizeF(8, 25);
    
    return missile;
}

GameObject BulletFactory::CreatePiercingBullet(
    Scene* scene,
    const PointF& position,
    float rotation,
    float damage,
    bool friendly,
    float bulletSpeed,
    float lifetime
) {
    if (!scene) return GameObject{0};
    
    auto bullet = scene->CreateSprite("PiercingBullet", ColorF::FromRGB(255, 255, 255), 20, 5);
    if (!bullet) return GameObject{0};
    
    auto bulletTransform = bullet.GetComponent<TransformComponent>();
    auto bulletPhysics = bullet.AddComponent<PhysicsComponent>();
    auto bulletComp = bullet.AddComponent<BulletComponent>();
    auto bulletCollision = bullet.AddComponent<CollisionComponent>();
    auto sprite = bullet.GetComponent<SpriteComponent>();
    
    if (sprite) {
        // 使用资源管理器加载精灵
        sprite->SetAsset("PiercingBullet");
    }
    
    if (!bulletTransform || !bulletPhysics || !bulletComp || !bulletCollision) {
        ECS::GetCoordinator().DestroyEntity(bullet);
        return GameObject{0};
    }
    
    bulletTransform->SetPosition(position);
    bulletTransform->rotation = rotation;
    
    float rad = rotation * 3.14159f / 180.0f;
    bulletPhysics->SetVelocity(cos(rad) * bulletSpeed, sin(rad) * bulletSpeed);
    bulletPhysics->drag = 0.0f;
    
    bulletComp->bulletType = BulletComponent::BulletType::Piercing;
    bulletComp->damage = damage;
    bulletComp->friendly = friendly;
    bulletComp->lifetime = lifetime;
    bulletComp->piercing = true;
    bulletComp->pierceCount = 3;
    bulletComp->color = ColorF::FromRGB(255, 255, 0);
    
    bulletCollision->shapeType = CollisionComponent::ShapeType::Rectangle;
    bulletCollision->size = SizeF(20, 5);
    
    return bullet;
}

GameObject BulletFactory::CreateExplosiveBullet(
    Scene* scene,
    const PointF& position,
    float rotation,
    float damage,
    bool friendly,
    float bulletSpeed,
    float lifetime
) {
    if (!scene) return GameObject{0};
    
    auto bullet = scene->CreateSprite("ExplosiveBullet", ColorF::FromRGB(255, 255, 255), 10, 10);
    if (!bullet) return GameObject{0};
    
    auto bulletTransform = bullet.GetComponent<TransformComponent>();
    auto bulletPhysics = bullet.AddComponent<PhysicsComponent>();
    auto bulletComp = bullet.AddComponent<BulletComponent>();
    auto bulletCollision = bullet.AddComponent<CollisionComponent>();
    auto sprite = bullet.GetComponent<SpriteComponent>();
    
    if (sprite) {
        // 使用资源管理器加载精灵
        sprite->SetAsset("ExplosiveBullet");
    }
    
    if (!bulletTransform || !bulletPhysics || !bulletComp || !bulletCollision) {
        ECS::GetCoordinator().DestroyEntity(bullet);
        return GameObject{0};
    }
    
    bulletTransform->SetPosition(position);
    bulletTransform->rotation = rotation;
    
    float rad = rotation * 3.14159f / 180.0f;
    bulletPhysics->SetVelocity(cos(rad) * bulletSpeed, sin(rad) * bulletSpeed);
    bulletPhysics->drag = 0.0f;
    
    bulletComp->bulletType = BulletComponent::BulletType::Explosive;
    bulletComp->damage = damage;
    bulletComp->friendly = friendly;
    bulletComp->lifetime = lifetime;
    bulletComp->explosionRadius = 50.0f;
    bulletComp->color = ColorF::FromRGB(255, 0, 0);
    
    bulletCollision->shapeType = CollisionComponent::ShapeType::Circle;
    bulletCollision->size = SizeF(10, 10);
    
    return bullet;
}

GameObject BulletFactory::CreateHomingBullet(
    Scene* scene,
    const PointF& position,
    float rotation,
    float damage,
    bool friendly,
    float bulletSpeed,
    float lifetime
) {
    if (!scene) return GameObject{0};
    
    auto bullet = scene->CreateSprite("HomingBullet", ColorF::FromRGB(255, 255, 255), 8, 8);
    if (!bullet) return GameObject{0};
    
    auto bulletTransform = bullet.GetComponent<TransformComponent>();
    auto bulletPhysics = bullet.AddComponent<PhysicsComponent>();
    auto bulletComp = bullet.AddComponent<BulletComponent>();
    auto bulletCollision = bullet.AddComponent<CollisionComponent>();
    auto sprite = bullet.GetComponent<SpriteComponent>();
    auto track = bullet.AddScriptComponent<TrackBulletComponent>();
    
    if (sprite) {
        // 使用资源管理器加载精灵
        sprite->SetAsset("HomingBullet");
    }
    
    if (!bulletTransform || !bulletPhysics || !bulletComp || !bulletCollision || !track) {
        ECS::GetCoordinator().DestroyEntity(bullet);
        return GameObject{0};
    }
    
    bulletTransform->SetPosition(position);
    bulletTransform->rotation = rotation;
    
    float rad = rotation * 3.14159f / 180.0f;
    bulletPhysics->SetVelocity(cos(rad) * bulletSpeed, sin(rad) * bulletSpeed);
    bulletPhysics->drag = 0.0f;
    
    bulletComp->bulletType = BulletComponent::BulletType::Homing;
    bulletComp->damage = damage;
    bulletComp->friendly = friendly;
    bulletComp->lifetime = 30.0f;//
    bulletComp->homingStrength = 0.1f;
    bulletComp->color = ColorF::FromRGB(128, 0, 255);
    
    bulletCollision->shapeType = CollisionComponent::ShapeType::Circle;
    bulletCollision->size = SizeF(8, 8);
    
    return bullet;
}

GameObject BulletFactory::CreateSlowBullet(
    Scene* scene,
    const PointF& position,
    float rotation,
    float damage,
    bool friendly,
    float bulletSpeed,
    float lifetime
) {
    if (!scene) return GameObject{0};
    
    auto bullet = scene->CreateSprite("SlowBullet", ColorF::FromRGB(0, 255, 255), 10, 10);
    if (!bullet) return GameObject{0};
    
    auto bulletTransform = bullet.GetComponent<TransformComponent>();
    auto bulletPhysics = bullet.AddComponent<PhysicsComponent>();
    auto bulletComp = bullet.AddComponent<BulletComponent>();
    auto bulletCollision = bullet.AddComponent<CollisionComponent>();
    
    if (!bulletTransform || !bulletPhysics || !bulletComp || !bulletCollision) {
        ECS::GetCoordinator().DestroyEntity(bullet);
        return GameObject{0};
    }
    
    bulletTransform->SetPosition(position);
    bulletTransform->rotation = rotation;
    
    float rad = rotation * 3.14159f / 180.0f;
    bulletPhysics->SetVelocity(cos(rad) * bulletSpeed, sin(rad) * bulletSpeed);
    bulletPhysics->drag = 0.0f;
    
    bulletComp->bulletType = BulletComponent::BulletType::Slow;
    bulletComp->damage = damage;
    bulletComp->friendly = friendly;
    bulletComp->lifetime = lifetime;
    bulletComp->slowFactor = 0.5f;
    bulletComp->slowDuration = 2.0f;
    bulletComp->color = ColorF::FromRGB(0, 255, 255);
    
    bulletCollision->shapeType = CollisionComponent::ShapeType::Circle;
    bulletCollision->size = SizeF(10, 10);
    
    return bullet;
}

GameObject BulletFactory::CreatePoisonBullet(
    Scene* scene,
    const PointF& position,
    float rotation,
    float damage,
    bool friendly,
    float bulletSpeed,
    float lifetime
) {
    if (!scene) return GameObject{0};
    
    auto bullet = scene->CreateSprite("PoisonBullet", ColorF::FromRGB(0, 255, 0), 10, 10);
    if (!bullet) return GameObject{0};
    
    auto bulletTransform = bullet.GetComponent<TransformComponent>();
    auto bulletPhysics = bullet.AddComponent<PhysicsComponent>();
    auto bulletComp = bullet.AddComponent<BulletComponent>();
    auto bulletCollision = bullet.AddComponent<CollisionComponent>();
    
    if (!bulletTransform || !bulletPhysics || !bulletComp || !bulletCollision) {
        ECS::GetCoordinator().DestroyEntity(bullet);
        return GameObject{0};
    }
    
    bulletTransform->SetPosition(position);
    bulletTransform->rotation = rotation;
    
    float rad = rotation * 3.14159f / 180.0f;
    bulletPhysics->SetVelocity(cos(rad) * bulletSpeed, sin(rad) * bulletSpeed);
    bulletPhysics->drag = 0.0f;
    
    bulletComp->bulletType = BulletComponent::BulletType::Poison;
    bulletComp->damage = damage;
    bulletComp->friendly = friendly;
    bulletComp->lifetime = lifetime;
    bulletComp->poisonDamage = damage * 0.2f;
    bulletComp->poisonDuration = 5.0f;
    bulletComp->color = ColorF::FromRGB(0, 255, 0);
    
    bulletCollision->shapeType = CollisionComponent::ShapeType::Circle;
    bulletCollision->size = SizeF(10, 10);
    
    return bullet;
}

void BulletFactory::CreateBulletByWeaponType(
    WeaponComponent::WeaponType weaponType,
    Scene* scene,
    const PointF& position,
    float rotation,
    float damage,
    bool friendly,
    float bulletSpeed
) {
    switch (weaponType) {
    case WeaponComponent::WeaponType::BasicLaser:
        CreateBasicLaser(scene, position, rotation, damage, friendly, bulletSpeed);
        break;
    case WeaponComponent::WeaponType::RapidLaser:
        CreateBasicLaser(scene, position, rotation, damage * 0.8f, friendly, bulletSpeed * 1.2f, 1.5f);
        break;
    case WeaponComponent::WeaponType::PiercingLaser:
        CreatePiercingBullet(scene, position, rotation, damage, friendly, bulletSpeed);
        break;
    case WeaponComponent::WeaponType::SpreadLaser:
        CreateSpreadLaser(scene, position, rotation, damage, friendly, bulletSpeed);
        break;
    case WeaponComponent::WeaponType::Missile:
        CreateMissile(scene, position, rotation, damage, friendly, bulletSpeed * 0.75f);
        break;
    case WeaponComponent::WeaponType::Beam:
        // 光束武器特殊处理，这里暂时使用基础激光
        CreateBasicLaser(scene, position, rotation, damage * 1.5f, friendly, bulletSpeed * 1.5f, 0.5f);
        break;
    case WeaponComponent::WeaponType::ExplosiveLaser:
        CreateExplosiveBullet(scene, position, rotation, damage * 1.2f, friendly, bulletSpeed);
        break;
    case WeaponComponent::WeaponType::HomingLaser:
        CreateHomingBullet(scene, position, rotation, damage, friendly, bulletSpeed);
        break;
    case WeaponComponent::WeaponType::SlowLaser:
        CreateSlowBullet(scene, position, rotation, damage * 0.9f, friendly, bulletSpeed);
        break;
    case WeaponComponent::WeaponType::PoisonLaser:
        CreatePoisonBullet(scene, position, rotation, damage * 0.8f, friendly, bulletSpeed);
        break;
    default:
        break;
    }
}
