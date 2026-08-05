export module StarSurvivor.Components.EnemyComponent;

import Utils;
import std;

import Framework;
import GameFramework.GameObject;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.SpriteComponent;
import GameFramework.Components.PhysicsComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.PropertyComponent;
import GameFramework.Components.ScriptComponent;
import StarSurvivor.Components.ExperienceComponent;
import StarSurvivor.Components.AudioComponent;

export class EnemyComponent : public ScriptComponent {
public:
    constexpr std::string GetName() const override { return "Enemy"; }
    enum class EnemyType { Scout, Interceptor, Turret, Destroyer, Carrier, Jammer };
    static const char* EnemyTypeToString(EnemyType t) {
        switch (t) {
        case EnemyType::Scout: return "Scout";
        case EnemyType::Interceptor: return "Interceptor";
        case EnemyType::Turret: return "Turret";
        case EnemyType::Destroyer: return "Destroyer";
        case EnemyType::Carrier: return "Carrier";
        case EnemyType::Jammer: return "Jammer";
        }
        return "Scout";
    }
    static EnemyType StringToEnemyType(const std::string& s) {
        if (s == "Interceptor") return EnemyType::Interceptor;
        if (s == "Turret") return EnemyType::Turret;
        if (s == "Destroyer") return EnemyType::Destroyer;
        if (s == "Carrier") return EnemyType::Carrier;
        if (s == "Jammer") return EnemyType::Jammer;
        return EnemyType::Scout;
    }
    void Serialize(Json::JsonValue& out) const override {
        out.Set("enemyType", Json::JsonValue::MakeString(EnemyTypeToString(enemyType)));
        out.Set("score", Json::JsonValue::MakeNumber(scoreValue));
        out.Set("exp", Json::JsonValue::MakeNumber(expValue));
        out.Set("moveSpeed", Json::JsonValue::MakeNumber(moveSpeed));
        out.Set("sightRange", Json::JsonValue::MakeNumber(sightRange));
    }
    void Deserialize(const Json::JsonValue& in) override {
        auto& et = in.Get("enemyType");
        if (et.IsString()) enemyType = StringToEnemyType(et.AsString());
        scoreValue = (int)in.Get("score").AsNumber();
        expValue = (int)in.Get("exp").AsNumber();
        moveSpeed = (float)in.Get("moveSpeed").AsNumber();
        sightRange = (float)in.Get("sightRange").AsNumber();
    }

    enum class Behavior { Straight, Chase, Stationary, Circle, Evade };

    EnemyComponent(EnemyType enemyType = EnemyType::Scout, int scoreValue = 10, int expValue = 5)
        :enemyType(enemyType),scoreValue(scoreValue),expValue(expValue) {}
    void Start();
    void Update(float deltaTime);
    void UpdateBehavior(float deltaTime);
    bool CanSeePlayer() const;
    
    GameObject GetPlayer() const {
        // 直接通过ECS系统查找名称为"Player"的实体
        auto& coordinator = ECS::GetCoordinator();
        auto allEntities = coordinator.GetAllEntities();
        for (auto entityID : allEntities) {
            auto entity = coordinator.GetEntity(entityID).lock();
            if (entity && entity->GetName() == "Player") {
                return GameObject(entityID);
            }
        }
        return GameObject();
    }

    EnemyType enemyType = EnemyType::Scout;
    Behavior behavior = Behavior::Straight;
    // 圆周运动起点（进入 Circle 时按当前位置计算，行为切换不瞬移）
    float circleStartAngle = 0;
    bool circleInitialized = false;
    float moveSpeed = 200.0f;
    float sightRange = 300.0f;
    float attackRange = 200.0f;
    float evadeDistance = 100.0f;
    float circleSpeed = 1.0f;
    int scoreValue;
    int expValue;

    float stateTimer = 0;
    bool isActive = true;

    // 伤害和死亡处理
    void TakeDamage(float amount);
    void Die();

protected:
    observer_ptr<TransformComponent> transform;
    std::shared_ptr<SpriteComponent> sprite;
    std::shared_ptr<PhysicsComponent> physics;
    std::shared_ptr<WeaponComponent> weapon;
    std::shared_ptr<PropertyComponent> health;
    std::shared_ptr<ExperienceComponent> experience;
    
    // 音效组件
    std::shared_ptr<SoundEffectComponent> shootSound;
    std::shared_ptr<SoundEffectComponent> damageSound;
    std::shared_ptr<SoundEffectComponent> deathSound;
};
