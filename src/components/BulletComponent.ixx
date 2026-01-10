export module StarSurvivor.Components.BulletComponent;

import <string>;
import Utils;
import Framework;
import StarSurvivor.Events;

export class BulletComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Bullet"; }
    enum class BulletType { Normal, Piercing, Explosive, Homing, Slow, Poison, Magic };    
    enum class DamageType { Physical, Magic, Fire, Ice, Lightning, Shadow, Light };
    virtual void Update(float deltaTime) {
        lifetime -= deltaTime;
        if (lifetime <= 0) {
            ECS::GetCoordinator().GetEventManager().Emit<EntityDestroyedEvent>(entityID);
        }
    }

    BulletType bulletType = BulletType::Normal;
    float damage = 10.0f;
    bool friendly = true;
    float lifetime = 2.0f;
    bool piercing = false;
    int pierceCount = 0;
    float speed = 500.0f;
    float size = 8.0f;
    float explosionRadius = 0.0f;
    float homingStrength = 0.0f;
    float slowFactor = 0.0f;
    float slowDuration = 0.0f;
    float poisonDamage = 0.0f;
    float poisonDuration = 0.0f;
    DamageType damageType = DamageType::Physical;
    ColorF color = ColorF(1.0f, 1.0f, 1.0f);
};
