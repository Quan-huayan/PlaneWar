module StarSurvivor.Components.BossComponent;

import GameFramework.Components.TransformComponent;
import GameFramework.Components.SpriteComponent;
import GameFramework.Components.PhysicsComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.PropertyComponent;

// BossComponent definitions

void BossComponent::Start() {
    EnemyComponent::Start();
    behavior = Behavior::Stationary;
    currentPhase = BossPhase::Phase1;
    if (health && health->HasProperty(PropertyType::Health)) {
        phaseHealthThreshold = health->GetMaxValue(PropertyType::Health) * 0.66f;
        phaseHealthThreshold2 = health->GetMaxValue(PropertyType::Health) * 0.33f;
    }
    
    // 如果有行为字符串，解析它
    if (!behaviorString.empty()) {
        float moveSpeed = 0, attackRate = 0, healthMultiplier = 0, damageMultiplier = 0;
        BehaviorParser::ParseBossBehavior(behaviorString, moveSpeed, attackRate, healthMultiplier, damageMultiplier, phases, specialAbilities);
        
        // 应用解析出的属性
        this->moveSpeed = moveSpeed;
        if (weapon) {
            weapon->fireRate *= attackRate;
            weapon->damage *= damageMultiplier;
        }
        if (health) {
            health->SetCurrentValue(PropertyType::Health, health->GetCurrentValue(PropertyType::Health) * healthMultiplier);
            health->SetMaxValue(PropertyType::Health, health->GetMaxValue(PropertyType::Health) * healthMultiplier);
        }
    }
}

void BossComponent::Update(float deltaTime) {
    EnemyComponent::Update(deltaTime);
    if (health && health->HasProperty(PropertyType::Health) && health->GetCurrentValue(PropertyType::Health) <= phaseHealthThreshold2 && currentPhase < BossPhase::Phase3) {
        TransitionToPhase(BossPhase::Phase3);
    } else if (health && health->HasProperty(PropertyType::Health) && health->GetCurrentValue(PropertyType::Health) <= phaseHealthThreshold && currentPhase < BossPhase::Phase2) {
        TransitionToPhase(BossPhase::Phase2);
    }
    UpdatePhaseBehavior(deltaTime);
}

void BossComponent::TransitionToPhase(BossPhase newPhase) {
    currentPhase = newPhase; phaseTimer = 0;
    switch (newPhase) {
    case BossPhase::Phase2:
        if (weapon) weapon->fireRate *= 1.5f;
        break;
    case BossPhase::Phase3:
        if (weapon) { weapon->fireRate *= 2.0f; weapon->damage *= 1.5f; }
        moveSpeed *= 1.3f;
        break;
    default: break;
    }
}

void BossComponent::UpdatePhaseBehavior(float deltaTime) {
    phaseTimer += deltaTime;
    switch (currentPhase) {
    case BossPhase::Phase1:
        if (phaseTimer >= 3.0f) { PerformSpecialAttack(); phaseTimer = 0; behavior = Behavior::Stationary; }
        break;
    case BossPhase::Phase2:
        if (phaseTimer >= 2.0f) { PerformDoubleAttack(); phaseTimer = 0; behavior = Behavior::Chase; }
        break;
    case BossPhase::Phase3:
        if (phaseTimer >= 1.0f) { PerformRapidFire(); phaseTimer = 0; behavior = Behavior::Circle;}
        break;
    default: break;
    }
}

void BossComponent::PerformSpecialAttack() {
    if (!transform || !weapon) return;
    PointF pos = transform->GetScreenPosition();
    float baseAngle = transform->rotation;
    for (int i = -2; i <= 2; ++i) weapon->Shoot(pos, baseAngle + (i * 20.0f));
}

void BossComponent::PerformDoubleAttack() { 
    PerformSpecialAttack();
    //隔一段时间后再次攻击
    //TODO
}

void BossComponent::PerformRapidFire() {
    if (!transform || !weapon) return;
    PointF pos = transform->GetScreenPosition();
    for (int i = 0; i < 3; ++i) weapon->Shoot(pos, transform->rotation + (i * 10.0f - 10.0f));
}

void BossComponent::SetBehaviorString(const std::string& behaviorString) {
    this->behaviorString = behaviorString;
    
    // 解析行为字符串
    float moveSpeed = 0, attackRate = 0, healthMultiplier = 0, damageMultiplier = 0;
    BehaviorParser::ParseBossBehavior(behaviorString, moveSpeed, attackRate, healthMultiplier, damageMultiplier, phases, specialAbilities);
    
    // 应用解析出的属性
    this->moveSpeed = moveSpeed;
    if (weapon) {
        weapon->fireRate *= attackRate;
        weapon->damage *= damageMultiplier;
    }
    if (health) {
        health->SetCurrentValue(PropertyType::Health, health->GetCurrentValue(PropertyType::Health) * healthMultiplier);
        health->SetMaxValue(PropertyType::Health, health->GetMaxValue(PropertyType::Health) * healthMultiplier);
    }
}

std::string BossComponent::GetBehaviorString() const {
    return behaviorString;
}