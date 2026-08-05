module StarSurvivor.Components.EnemyComponent;
import Framework.Platform;
import GameFramework.Screen;
import StarSurvivor.Systems.AudioSystem;
import StarSurvivor.AssetIds;

// EnemyComponent definition

void EnemyComponent::Start() {
    transform = GetComponent<TransformComponent>();
    sprite = GetComponent<SpriteComponent>();
    physics = GetComponent<PhysicsComponent>();
    weapon = GetComponent<WeaponComponent>();
    health = GetComponent<PropertyComponent>();
    
    // 初始化音效组件（经 AudioSystem 按资产 ID 动态加载，路径集中在 manifest）
    if (auto audioSystem = ECS::GetCoordinator().GetSystemManager().GetSystem<AudioSystem>()) {
        shootSound = audioSystem->CreateSoundEffectByAsset(AssetSoundEnemyShoot);
        damageSound = audioSystem->CreateSoundEffectByAsset(AssetSoundEnemyDamage);
        deathSound = audioSystem->CreateSoundEffectByAsset(AssetSoundEnemyDeath);
    }
    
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
            // 直接面向移动方向（原代码 fmod(rotation+900,360)-180 恒等无意义，
            // 且 SetAngularVelocity 的物理旋转与直接设置 rotation 冲突导致实体抖动/诡异旋转）
            float angle = std::atan2(direction.y, direction.x) * 180.0f / 3.14159f;
            transform->rotation = angle;
            physics->SetAngularVelocity(0);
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
        // 围绕玩家圆周运动（相机跟随玩家，世界坐标圆心必须取玩家位置，
        // 用屏幕中心常数会瞬移到玩家出生点附近——既"瞬移"又会撞死玩家）
        if (physics) physics->SetVelocity(0, 0); // 圆周运动按位置驱动，清除残留速度防抖动
        float radius = 100.0f;
        // 进入圆周时以当前位置为起点（行为切换不瞬移）
        if (!circleInitialized) {
            float dx = enemyPos.x - playerPos.x;
            float dy = enemyPos.y - playerPos.y;
            circleStartAngle = std::atan2(dy, dx);
            circleInitialized = true;
        }
        float angle = circleStartAngle + stateTimer * circleSpeed;
        PointF center = playerPos;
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
    default:
        circleInitialized = false;
        break;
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
    { std::FILE* f = std::fopen("collision.log", "a"); if (f) { std::fprintf(f, "tdmg: h=%p hp=%f dmg=%f\n", (void*)health.get(), health ? health->GetCurrentValue(PropertyType::Health) : -1.0f, amount); std::fclose(f); } }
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