module;


export module StarSurvivor.Components.PlayerShipComponent;

import std;

import Logger;
import Utils;
import Framework;
import GameFramework.GameObject;
import GameFramework.InputSystem;
import StarSurvivor.Game.Config;
import GameFramework.Components.ScriptComponent;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.SpriteComponent;
import GameFramework.Components.PhysicsComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.BulletComponent;
import GameFramework.Components.CollisionComponent;
import StarSurvivor.Components.MagicComponent;
import StarSurvivor.Components.AudioComponent;
import StarSurvivor.Systems.MagicSystem;
import StarSurvivor.Systems.StorySystem;

export class PlayerShipComponent : public ScriptComponent {
public:
    constexpr std::string GetName() const override { return "PlayerShip"; }
    enum class ShipType { Guardian, Ranger, Fortress };
    static const char* ShipTypeToString(ShipType t) {
        switch (t) {
        case ShipType::Guardian: return "Guardian";
        case ShipType::Ranger: return "Ranger";
        case ShipType::Fortress: return "Fortress";
        }
        return "Fortress";
    }
    static ShipType StringToShipType(const std::string& s) {
        if (s == "Guardian") return ShipType::Guardian;
        if (s == "Ranger") return ShipType::Ranger;
        return ShipType::Fortress;
    }
    void Serialize(Json::JsonValue& out) const override {
        out.Set("shipType", Json::JsonValue::MakeString(ShipTypeToString(shipType)));
        out.Set("moveSpeed", Json::JsonValue::MakeNumber(moveSpeed));
        out.Set("fireRate", Json::JsonValue::MakeNumber(fireRate));
        auto c = Json::JsonValue::MakeObject();
        c.Set("r", Json::JsonValue::MakeNumber(normalColor.r));
        c.Set("g", Json::JsonValue::MakeNumber(normalColor.g));
        c.Set("b", Json::JsonValue::MakeNumber(normalColor.b));
        out.Set("normalColor", std::move(c));
    }
    void Deserialize(const Json::JsonValue& in) override {
        auto& st = in.Get("shipType");
        if (st.IsString()) shipType = StringToShipType(st.AsString());
        moveSpeed = (float)in.Get("moveSpeed").AsNumber();
        fireRate = (float)in.Get("fireRate").AsNumber();
        auto& nc = in.Get("normalColor");
        if (nc.IsObject()) {
            normalColor = ColorF::FromRGB(
                (float)nc.Get("r").AsNumber(), (float)nc.Get("g").AsNumber(), (float)nc.Get("b").AsNumber());
        }
    }


    ~PlayerShipComponent() override;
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
        LogTrace("Player Die.");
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
    float speedMultiplier = 1.0f;
    float cooldownMultiplier = 1.0f;

private:
    // 按键订阅注册 ID（析构时取消，防止组件销毁后回调访问悬挂 this）
    InputSystem::CallbackID keyPressSubID = 0;

    observer_ptr<TransformComponent> transform;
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