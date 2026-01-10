export module StarSurvivor.Components.EnemyComponent;

import <string>;
import <memory>;
import <cmath>;
import Framework;
import Framework.GameObject;
import Framework.Scene;
import GameFramework;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Components.PhysicsComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.ScriptComponent;
import StarSurvivor.Components.ExperienceComponent;

export class EnemyComponent : public ScriptComponent {
public:
    constexpr std::string GetName() const override { return "Enemy"; }
    enum class EnemyType { Scout, Interceptor, Turret, Destroyer, Carrier, Jammer };
    enum class Behavior { Straight, Chase, Stationary, Circle, Evade };

    EnemyComponent(EnemyType enemyType = EnemyType::Scout, int scoreValue = 10, int expValue = 5)
        :enemyType(enemyType),scoreValue(scoreValue),expValue(expValue) {}
    void Start();
    void Update(float deltaTime);
    void UpdateBehavior(float deltaTime);
    bool CanSeePlayer() const;
    
    GameObject GetPlayer() const {
        auto scene = GetCurrentScene(); if (!scene) return GameObject();
        return scene->FindGameObject("Player");
    }

    Scene* GetCurrentScene() const { return GetGameFramework().GetCurrentScene(); }

    EnemyType enemyType = EnemyType::Scout;
    Behavior behavior = Behavior::Straight;
    float moveSpeed = 200.0f;
    float sightRange = 300.0f;
    float attackRange = 200.0f;
    float evadeDistance = 100.0f;
    float circleSpeed = 1.0f;
    int scoreValue;
    int expValue;

    float stateTimer = 0;
    bool isActive = true;

protected:
    std::shared_ptr<TransformComponent> transform;
    std::shared_ptr<SpriteComponent> sprite;
    std::shared_ptr<PhysicsComponent> physics;
    std::shared_ptr<WeaponComponent> weapon;
    std::shared_ptr<PropertyComponent> health;
    std::shared_ptr<ExperienceComponent> experience;
};
