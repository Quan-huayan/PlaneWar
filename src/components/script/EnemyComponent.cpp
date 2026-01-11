module StarSurvivor.Components.EnemyComponent;

// EnemyComponent definition

void EnemyComponent::Start() {
    transform = GetComponent<TransformComponent>();
    sprite = GetComponent<SpriteComponent>();
    physics = GetComponent<PhysicsComponent>();
    weapon = GetComponent<WeaponComponent>();
    health = GetComponent<PropertyComponent>();
    
    // 初始化音效组件
    shootSound = std::make_shared<SoundEffectComponent>(L"assets/audio/enemy_shoot.wav");
    damageSound = std::make_shared<SoundEffectComponent>(L"assets/audio/enemy_damage.wav");
    deathSound = std::make_shared<SoundEffectComponent>(L"assets/audio/enemy_death.wav");
    
    // 设置音效音量
    shootSound->SetVolume(0.4f);
    damageSound->SetVolume(0.6f);
    deathSound->SetVolume(0.8f);
    
    switch (enemyType) {
    case EnemyType::Scout: behavior = Behavior::Straight; moveSpeed = 200.0f; break;
    case EnemyType::Interceptor: behavior = Behavior::Chase; moveSpeed = 250.0f; break;
    case EnemyType::Turret: behavior = Behavior::Stationary; break;
    case EnemyType::Destroyer: behavior = Behavior::Circle; moveSpeed = 180.0f; break;
    case EnemyType::Carrier: behavior = Behavior::Stationary; moveSpeed = 100.0f; break;
    case EnemyType::Jammer: behavior = Behavior::Evade; moveSpeed = 220.0f; break;
    default: break;
    }
}

void EnemyComponent::Update(float deltaTime) {
    if (!transform || !health || !health->HasProperty(PropertyType::Health) || health->GetCurrentValue(PropertyType::Health) <= 0) return;
    UpdateBehavior(deltaTime);
    if (weapon && weapon->CanShoot() && CanSeePlayer()) {
        weapon->Shoot(transform->GetScreenPosition(), transform->rotation);
        // 播放射击音效
        if (shootSound) shootSound->PlayOneShot();
    }
    stateTimer += deltaTime;
}

void EnemyComponent::UpdateBehavior(float deltaTime) {
    if (!transform) return;
    auto player = GetPlayer();
    if (!player) return;
    PointF playerPos = player.GetComponent<TransformComponent>()->GetScreenPosition();
    PointF enemyPos = transform->GetScreenPosition();
    switch (behavior) {
    case Behavior::Straight:
        if (physics) physics->SetVelocity(moveSpeed, 0);
        break;
    case Behavior::Chase: {
        PointF direction(playerPos.x - enemyPos.x, playerPos.y - enemyPos.y);
        float distance = std::sqrt(direction.x*direction.x + direction.y*direction.y);
        if (distance > 0 && physics) {
            direction.x /= distance; direction.y /= distance;
            physics->SetVelocity(direction.x * moveSpeed, direction.y * moveSpeed);
            float angle = std::atan2(direction.y, direction.x) * 180.0f / 3.14159f;
            transform->rotation = std::fmod(transform->rotation + 900.0f, 360.0f) - 180.0f;
            physics->SetAngularVelocity(std::fmod(transform->rotation - angle, 180.0f)*1.6f);
        }
        break;
    }
    case Behavior::Stationary: {
        if (physics) physics->SetVelocity(0,0);
        PointF direction(playerPos.x - enemyPos.x, playerPos.y - enemyPos.y);
        float distance = std::sqrt(direction.x*direction.x + direction.y*direction.y);
        if (distance < sightRange)
        {
            float angle = std::atan2(direction.y, direction.x) * 180.0f / 3.14159f;
            transform->rotation = angle;
        }
        break;
    }
    case Behavior::Circle: {
        float radius = 100.0f;
        float angle = stateTimer * circleSpeed;
        PointF center(400,300);
        PointF newPos(center.x + std::cos(angle)*radius, center.y + std::sin(angle)*radius);
        transform->SetPosition(newPos);
        PointF direction(std::cos(angle + 3.14159f/2), std::sin(angle + 3.14159f/2));
        float lookAngle = std::atan2(direction.y, direction.x) * 180.0f / 3.14159f;
        transform->rotation = lookAngle;
        break;
    }
    case Behavior::Evade: {
        PointF direction(playerPos.x - enemyPos.x, playerPos.y - enemyPos.y);
        float distance = std::sqrt(direction.x*direction.x + direction.y*direction.y);
        if (distance < evadeDistance && physics) {
            direction.x = -direction.x / distance; direction.y = -direction.y / distance;
            physics->SetVelocity(direction.x * moveSpeed, direction.y * moveSpeed);
        }
        break;
    }
    default: break;
    }
}

bool EnemyComponent::CanSeePlayer() const {
    auto player = GetPlayer(); if (!player) return false;
    PointF playerPos = player.GetComponent<TransformComponent>()->GetScreenPosition();
    PointF enemyPos = transform->GetScreenPosition();
    float distance = std::sqrt(std::pow(playerPos.x - enemyPos.x,2) + std::pow(playerPos.y - enemyPos.y,2));
    return distance < sightRange;
}

void EnemyComponent::TakeDamage(float amount) {
    if (!health || !health->HasProperty(PropertyType::Health)) return;
    
    health->ModifyCurrentValue(PropertyType::Health, -amount);
    if (health->GetCurrentValue(PropertyType::Health) <= 0) {
        Die();
    } else {
        // 播放受伤害音效
        if (damageSound) damageSound->PlayOneShot();
    }
}

void EnemyComponent::Die() {
    isActive = false;
    // 播放死亡音效
    if (deathSound) deathSound->PlayOneShot();
    
    // 这里可以添加死亡动画和其他死亡效果
}