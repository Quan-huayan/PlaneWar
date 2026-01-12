module;

#include "pch.h"

export module StarSurvivor.Components.PlayerShipComponent;

import <string>;
import <vector>;
import <functional>;
import Logger;
import Utils;
import Framework;
import Framework.GameObject;
import StarSurvivor.Game.Config;
import StarSurvivor.Components.ScriptComponent;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Components.PhysicsComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.CollisionComponent;
import StarSurvivor.Components.MagicComponent;
import StarSurvivor.Components.AudioComponent;
import StarSurvivor.Systems.MagicSystem;
import StarSurvivor.Systems.StorySystem;

export class PlayerShipComponent : public ScriptComponent {
public:
    constexpr std::string GetName() const override { return "PlayerShip"; }
    enum class ShipType { Guardian, Ranger, Fortress };

    void Start() override;
    void Update(float deltaTime) override;
    void HandleMovement(float deltaTime);
    void Shoot();
    void UseSpecialAbility();
    void UseMagicAbility(MagicSystem::MagicType magicType);
    void OnCollision(ECS::EntityID other);
    void TakeDamage(float amount);
    void TakeDamage(float amount, BulletComponent::DamageType damageType);
    void Die()
    {
        if (onPlayerDeath) onPlayerDeath();
        LOG_TRACE("Player Die.");
        // 播放死亡音效
        if (deathSound) deathSound->PlayOneShot();
    }
    void AddWeapon(const std::shared_ptr<WeaponComponent>& weapon);
    void SummonDrone();
    void SetMagicType(MagicSystem::MagicType type);
    MagicSystem::MagicType GetMagicType() const { return currentMagicType; }
    
    // Get方法，用于HUD显示
    float GetSpecialCooldown() const { return specialCooldown; }
    float GetSpecialCooldownTime() const { return specialCooldownTime; }
    float GetMagicCooldown() const { return magicCooldown; }
    float GetMagicCooldownTime() const { return magicCooldownTime; }
    float GetLastShotTime() const { return lastShotTime; }
    float GetFireRate() const { return fireRate; }

    ShipType shipType = ShipType::Fortress;
    float moveSpeed = 300.0f;
    float fireRate = 3.0f;
    float dashPower = 500.0f;
    float specialCooldownTime = 10.0f;
    float magicCooldownTime = 5.0f;

    bool canShoot = false;
    bool canUseSpecial = true;
    bool canUseMagic = true;
    bool useMouseControl = false;
    float invincibleTime = 0;
    float lastShotTime = 0;
    float specialCooldown = 0;
    float magicCooldown = 0;

    ColorF normalColor = ColorF::FromRGB(0, 120, 255);
    std::function<void()> onPlayerDeath;
    float maxHealth = 100.0f;
    float currentHealth = 100.0f;
    float speedMultiplier = 1.0f;
    float cooldownMultiplier = 1.0f;

private:
    std::shared_ptr<TransformComponent> transform;
    std::shared_ptr<SpriteComponent> sprite;
    std::shared_ptr<PhysicsComponent> physics;
    std::shared_ptr<CollisionComponent> collision;
    std::shared_ptr<PropertyComponent> health;
    std::vector<std::shared_ptr<WeaponComponent>> weapons;
    std::vector<std::weak_ptr<ECS::Entity>> drones;
    
    // 音效组件
    std::shared_ptr<SoundEffectComponent> shootSound;
    std::shared_ptr<SoundEffectComponent> damageSound;
    std::shared_ptr<SoundEffectComponent> deathSound;
    std::shared_ptr<SoundEffectComponent> specialSound;
    std::shared_ptr<SoundEffectComponent> magicSound;
    
    // 魔法体系相关
    MagicSystem::MagicType currentMagicType = MagicSystem::MagicType::Arcane;
    float magicPower = 1.0f;
    float magicCooldownReduction = 0.0f;
    float magicCostReduction = 0.0f;
};