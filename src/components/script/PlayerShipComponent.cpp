// PlayerShipComponent.cpp
module;

#include "../../pch.h"

module StarSurvivor.Components.PlayerShipComponent;

// PlayerShipComponent definitions

void PlayerShipComponent::Start() {
    LOG_INFO("Player Script Start Running.");
    transform = GetComponent<TransformComponent>();
    sprite = GetComponent<SpriteComponent>();
    physics = GetComponent<PhysicsComponent>();
    collision = GetComponent<CollisionComponent>();
    health = GetComponent<PropertyComponent>();

    if (collision) {
        collision->onCollisionEnter = [this](ECS::EntityID other) { OnCollision(other); };
    }

    // 读取配置
    auto& configManager = GetGameFramework().GetConfigManager();
    auto& config = configManager.GetConfig();
    moveSpeed = config.player.moveSpeed;
    fireRate = config.player.fireRate;
    dashPower = config.player.dashPower;
    specialCooldownTime = config.player.specialCooldownTime;

    // 订阅输入事件
    auto inputSystem = GetGameFramework().GetInputSystem();
    if (inputSystem) {
        // 订阅按键按下事件
        inputSystem->SubscribeToKeyPressEvent([this](int keyCode, bool pressed) {
            if (pressed) {
                if (keyCode == 'F' && canUseSpecial) {
                    UseSpecialAbility();
                }
            }
        });
    }

    lastShotTime = 0;
    specialCooldown = 0;
}

void PlayerShipComponent::Update(float deltaTime) {
    if (!transform || !health || !health->HasProperty(PropertyType::Health) || health->GetCurrentValue(PropertyType::Health) <= 0) return;

    lastShotTime += deltaTime;
    if (specialCooldown > 0) specialCooldown -= deltaTime;

    HandleMovement(deltaTime);

    if (canShoot && lastShotTime >= 1.0f / fireRate) {
        LOG_INFO("Player Ship Shooting.");
        Shoot();
        lastShotTime = 0;
    }

    if (specialCooldown <= 0) canUseSpecial = true;

    if (invincibleTime > 0) {
        invincibleTime -= deltaTime;
        if (invincibleTime <= 0 && sprite) sprite->SetColor(normalColor);
    }

    //for (auto& ability : abilities) ability.Update(deltaTime);
}

void PlayerShipComponent::HandleMovement(float deltaTime) {
    auto inputSystem = GetGameFramework().GetInputSystem();
    if (!inputSystem || !transform) return;

    float moveX = 0, moveY = 0, rotate = 0;
    if (inputSystem->GetKey('W') || inputSystem->GetKey(VK_UP)) moveY -= 1;
    if (inputSystem->GetKey('S') || inputSystem->GetKey(VK_DOWN)) moveY += 1;
    if (inputSystem->GetKey('A') || inputSystem->GetKey(VK_LEFT)) moveX -= 1;
    if (inputSystem->GetKey('D') || inputSystem->GetKey(VK_RIGHT)) moveX += 1;
    if (inputSystem->GetKey('E') || inputSystem->GetKey(VK_OEM_COMMA)) rotate -= 1;
    if (inputSystem->GetKey('R') || inputSystem->GetKey(VK_OEM_PERIOD)) rotate += 1;

    if (useMouseControl) {
        auto mousePos = inputSystem->GetMousePosition();
        PointF screenCenter(400, 300);
        PointF direction(mousePos.x - screenCenter.x, mousePos.y - screenCenter.y);
        float maxDistance = 200.0f;
        float distance = sqrt(direction.x * direction.x + direction.y * direction.y);
        if (distance > maxDistance) { direction.x = (direction.x / distance) * maxDistance; direction.y = (direction.y / distance) * maxDistance; }
        transform->SetPosition({screenCenter.x + direction.x, screenCenter.y + direction.y});
    } else {
        float rad = transform->rotation * 3.141592f / 180.0f ;
        if (physics) physics->SetVelocity(moveX * moveSpeed * std::cos(rad) - moveY * moveSpeed * std::sin(rad), 
        moveX * moveSpeed * std::sin(rad) + moveY * moveSpeed * std::cos(rad)
        ), 
            physics->SetAngularVelocity(rotate * 180.0f);
        else transform->Translate(moveX * moveSpeed * deltaTime, moveY * moveSpeed * deltaTime);
    }

    canShoot = inputSystem->GetMouseButton(0) || inputSystem->GetKey(VK_SPACE);
}

void PlayerShipComponent::Shoot() {
    if (!transform) return;
    PointF pos = transform->GetScreenPosition();
    for (auto& weapon : weapons) if (weapon->CanShoot()) weapon->Shoot(pos, transform->rotation - 90);
}

void PlayerShipComponent::UseSpecialAbility() {
    if (!canUseSpecial || specialCooldown > 0) return;
    switch (shipType) {
    case ShipType::Guardian:
        invincibleTime = 3.0f; if (sprite) sprite->SetColor(ColorF::FromRGB(0,255,255,0.7f)); break;
    case ShipType::Ranger:
        if (physics) physics->ApplyImpulse(dashPower * 10, 0); break;
    case ShipType::Fortress:
        //SummonDrone(); break;
    default: break;
    }
    specialCooldown = specialCooldownTime; canUseSpecial = false;
}

void PlayerShipComponent::OnCollision(ECS::EntityID other) {
    if (invincibleTime > 0) return;
    GameObject otherObj(other);
    if (otherObj.HasComponent<EnemyComponent>()) TakeDamage(10);
    if (otherObj.HasComponent<BulletComponent>()) {
        auto bullet = otherObj.GetComponent<BulletComponent>(); if (bullet && !bullet->friendly) TakeDamage(bullet->damage);
    }
}

void PlayerShipComponent::TakeDamage(float amount, BulletComponent::DamageType damageType) {
    if (!health || invincibleTime > 0 || !health->HasProperty(PropertyType::Health)) return;
    
    // 检查魔法组件
    auto magicComponent = ECS::GetCoordinator().GetComponent<MagicComponent>(entityID);
    float finalDamage = amount;
    
    // 应用魔法抗性
    if (magicComponent && (damageType == BulletComponent::DamageType::Magic ||
                          damageType == BulletComponent::DamageType::Fire ||
                          damageType == BulletComponent::DamageType::Ice ||
                          damageType == BulletComponent::DamageType::Lightning ||
                          damageType == BulletComponent::DamageType::Shadow ||
                          damageType == BulletComponent::DamageType::Light)) {
        finalDamage *= (1.0f - magicComponent->magicResistance * 0.01f);
    }
    
    // 应用护盾
    if (magicComponent && magicComponent->hasShield) {
        if (magicComponent->shieldStrength >= finalDamage) {
            magicComponent->shieldStrength -= finalDamage;
            finalDamage = 0.0f;
        } else {
            finalDamage -= magicComponent->shieldStrength;
            magicComponent->RemoveShield();
        }
    }
    
    // 应用剩余伤害
    if (finalDamage > 0) {
        health->ModifyCurrentValue(PropertyType::Health, -finalDamage);
        if (health->GetCurrentValue(PropertyType::Health) <= 0) Die();
        else { if (sprite) sprite->SetColor(ColorF::FromRGB(255,0,0,0.5f)); invincibleTime = 0.5f; }
        LOG_TRACE("Player Health:" + std::to_string(health->GetCurrentValue(PropertyType::Health)));
    }
}

void PlayerShipComponent::TakeDamage(float amount) {
    TakeDamage(amount, BulletComponent::DamageType::Physical);
}

void PlayerShipComponent::AddWeapon(const std::shared_ptr<WeaponComponent>& weapon) { weapons.push_back(weapon); }

//void PlayerShipComponent::AddAbility(const SpecialAbility& ability) { abilities.push_back(ability); }
/*
void PlayerShipComponent::SummonDrone() {
    auto gameFramework = GetGameFramework(); auto scene = gameFramework.GetCurrentScene();
    if (!scene) return;
    auto drone = scene->CreateSprite("Drone", ColorF::FromRGB(100,100,200), 20,20);
    if (drone && transform) {
        auto droneTransform = drone.GetComponent<Scene::TransformComponent>();
        auto droneAI = drone.AddComponent<DroneAIComponent>();
        auto droneWeapon = drone.AddComponent<WeaponComponent>();
        if (droneTransform) droneTransform->SetPosition(transform->GetScreenPosition());
    }
}*/