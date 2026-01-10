export module StarSurvivor.Components.MagicComponent;

import <string>;
import <vector>;
import <memory>;
import <sstream>;
import Logger;
import Framework;
import GameFramework;
import StarSurvivor.Systems.StorySystem;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.PhysicsComponent;
import StarSurvivor.Components.CollisionComponent;

export class MagicComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Magic"; };
    void Serialize(std::stringstream& ss) const override;
    void Deserialize(std::stringstream& ss) override;
    
    // 魔法能量
    float mana = 100.0f;
    float maxMana = 100.0f;
    float manaRegen = 10.0f; // 每秒回复
    
    // 魔法体系
    std::shared_ptr<MagicSystem> currentMagicSystem;
    std::vector<std::shared_ptr<MagicSystem>> unlockedMagicSystems;
    
    // 魔法冷却
    float magicCooldown = 0.0f;
    float maxMagicCooldown = 3.0f;
    
    // 魔法效果
    bool hasShield = false;
    float shieldStrength = 0.0f;
    float shieldDuration = 0.0f;
    float shieldTimer = 0.0f;
    
    // 魔法增强
    float magicPowerBonus = 1.0f;
    float manaEfficiencyBonus = 1.0f;
    float cooldownReductionBonus = 1.0f;
    
    // 魔法抗性
    float magicResistance = 0.0f;
    
    // 方法
    void Update(float deltaTime);
    bool CanCastMagic() const;
    void CastMagic();
    void AddMana(float amount);
    void RemoveMana(float amount);
    void AddMagicSystem(const std::shared_ptr<MagicSystem>& magicSystem);
    void SetCurrentMagicSystem(MagicSystem::MagicType type);
    float GetManaPercentage() const;
    void ApplyShield(float strength, float duration);
    void RemoveShield();
    void CreateMagicProjectile(BulletComponent::DamageType damageType, float damage);
    ColorF GetMagicColor(BulletComponent::DamageType damageType);
};

void MagicComponent::Serialize(std::stringstream& ss) const {
    ss << mana << " " << maxMana << " " << manaRegen << " ";
    ss << magicCooldown << " " << maxMagicCooldown << " ";
    ss << hasShield << " " << shieldStrength << " " << shieldDuration << " " << shieldTimer << " ";
    ss << magicPowerBonus << " " << manaEfficiencyBonus << " " << cooldownReductionBonus << " ";
    ss << magicResistance;
}

void MagicComponent::Deserialize(std::stringstream& ss) {
    ss >> mana >> maxMana >> manaRegen;
    ss >> magicCooldown >> maxMagicCooldown;
    ss >> hasShield >> shieldStrength >> shieldDuration >> shieldTimer;
    ss >> magicPowerBonus >> manaEfficiencyBonus >> cooldownReductionBonus;
    ss >> magicResistance;
}

void MagicComponent::Update(float deltaTime) {
    // 恢复魔法能量
    if (mana < maxMana) {
        mana += manaRegen * deltaTime;
        if (mana > maxMana) {
            mana = maxMana;
        }
    }
    
    // 减少魔法冷却
    if (magicCooldown > 0) {
        magicCooldown -= deltaTime * cooldownReductionBonus;
        if (magicCooldown < 0) {
            magicCooldown = 0;
        }
    }
    
    // 更新护盾
    if (hasShield) {
        shieldTimer += deltaTime;
        if (shieldTimer >= shieldDuration) {
            RemoveShield();
        }
    }
}

bool MagicComponent::CanCastMagic() const {
    return mana >= 20.0f && magicCooldown <= 0 && currentMagicSystem != nullptr;
}

void MagicComponent::CastMagic() {
    if (!CanCastMagic()) return;
    
    // 消耗魔法能量
    RemoveMana(20.0f * manaEfficiencyBonus);
    
    // 设置冷却
    magicCooldown = maxMagicCooldown * cooldownReductionBonus;
    
    // 根据当前魔法体系应用不同效果
    if (currentMagicSystem) {
        LOG_INFO("Casting magic: " + currentMagicSystem->GetName());
        
        // 根据魔法类型应用不同效果
        switch (currentMagicSystem->GetType()) {
        case MagicSystem::MagicType::Elemental:
            // 元素魔法效果：根据等级增强
            ApplyShield(50.0f * currentMagicSystem->GetLevel(), 5.0f);
            CreateMagicProjectile(BulletComponent::DamageType::Fire, 30.0f * currentMagicSystem->GetLevel());
            break;
        case MagicSystem::MagicType::SpaceTime:
            // 时空魔法效果：减速敌人
            CreateMagicProjectile(BulletComponent::DamageType::Ice, 25.0f * currentMagicSystem->GetLevel());
            break;
        case MagicSystem::MagicType::LifeForce:
            // 生命魔法效果：治疗
            // 这里需要与PropertyComponent集成
            break;
        case MagicSystem::MagicType::Arcane:
            // 奥术魔法效果：纯粹伤害
            CreateMagicProjectile(BulletComponent::DamageType::Magic, 40.0f * currentMagicSystem->GetLevel());
            break;
        case MagicSystem::MagicType::Shadow:
            // 暗影魔法效果：腐蚀
            CreateMagicProjectile(BulletComponent::DamageType::Shadow, 35.0f * currentMagicSystem->GetLevel());
            break;
        case MagicSystem::MagicType::Light:
            // 光明魔法效果：祝福
            CreateMagicProjectile(BulletComponent::DamageType::Light, 35.0f * currentMagicSystem->GetLevel());
            break;
        }
    }
}

void MagicComponent::AddMana(float amount) {
    mana += amount;
    if (mana > maxMana) {
        mana = maxMana;
    }
}

void MagicComponent::RemoveMana(float amount) {
    mana -= amount;
    if (mana < 0) {
        mana = 0;
    }
}

void MagicComponent::AddMagicSystem(const std::shared_ptr<MagicSystem>& magicSystem) {
    // 检查是否已经存在
    for (const auto& existing : unlockedMagicSystems) {
        if (existing->GetType() == magicSystem->GetType()) {
            return;
        }
    }
    
    unlockedMagicSystems.push_back(magicSystem);
    
    // 如果当前没有激活的魔法体系，设置为第一个
    if (currentMagicSystem == nullptr) {
        currentMagicSystem = magicSystem;
    }
}

void MagicComponent::SetCurrentMagicSystem(MagicSystem::MagicType type) {
    for (const auto& magicSystem : unlockedMagicSystems) {
        if (magicSystem->GetType() == type) {
            currentMagicSystem = magicSystem;
            return;
        }
    }
}

float MagicComponent::GetManaPercentage() const {
    return (maxMana > 0) ? (mana / maxMana) : 0.0f;
}

void MagicComponent::ApplyShield(float strength, float duration) {
    hasShield = true;
    shieldStrength = strength;
    shieldDuration = duration;
    shieldTimer = 0.0f;
}

void MagicComponent::RemoveShield() {
    hasShield = false;
    shieldStrength = 0.0f;
    shieldDuration = 0.0f;
    shieldTimer = 0.0f;
}

void MagicComponent::CreateMagicProjectile(BulletComponent::DamageType damageType, float damage) {
    auto scene = GetGameFramework().GetCurrentScene();
    if (!scene) return;
    
    auto transform = ECS::GetCoordinator().GetComponent<TransformComponent>(entityID);
    if (!transform) return;
    
    // 创建魔法子弹
    auto projectile = scene->CreateSprite("MagicProjectile", GetMagicColor(damageType), 8, 8);
    if (projectile) {
        auto projTransform = projectile.GetComponent<TransformComponent>();
        auto projPhysics = projectile.AddComponent<PhysicsComponent>();
        auto projBullet = projectile.AddComponent<BulletComponent>();
        auto projCollision = projectile.AddComponent<CollisionComponent>();
        
        if (projTransform) {
            projTransform->SetPosition(transform->GetScreenPosition());
        }
        
        if (projPhysics) {
            projPhysics->SetVelocity(0.0f, -600.0f);
        }
        
        if (projBullet) {
            projBullet->bulletType = BulletComponent::BulletType::Magic;
            projBullet->damageType = damageType;
            projBullet->damage = damage;
            projBullet->friendly = true;
            projBullet->lifetime = 1.5f;
            projBullet->speed = 600.0f;
            projBullet->color = GetMagicColor(damageType);
        }
        
        if (projCollision) {
            projCollision->shapeType = CollisionComponent::ShapeType::Circle;
            projCollision->radius = 4.0f;
        }
    }
}

ColorF MagicComponent::GetMagicColor(BulletComponent::DamageType damageType) {
    switch (damageType) {
    case BulletComponent::DamageType::Fire:
        return ColorF::FromRGB(255, 100, 0);
    case BulletComponent::DamageType::Ice:
        return ColorF::FromRGB(100, 200, 255);
    case BulletComponent::DamageType::Magic:
        return ColorF::FromRGB(150, 100, 255);
    case BulletComponent::DamageType::Shadow:
        return ColorF::FromRGB(80, 20, 120);
    case BulletComponent::DamageType::Light:
        return ColorF::FromRGB(255, 255, 150);
    default:
        return ColorF::FromRGB(255, 255, 255);
    }
}
