module StarSurvivor.Components.BossComponent;

import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Components.PhysicsComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.PropertyComponent;

// BossComponent definitions

void BossComponent::Start() {
    EnemyComponent::Start();
    currentPhase = BossPhase::Phase1;
    if (health && health->HasProperty(PropertyType::Health)) {
        phaseHealthThreshold = health->GetMaxValue(PropertyType::Health) * 0.66f;
        phaseHealthThreshold2 = health->GetMaxValue(PropertyType::Health) * 0.33f;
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
        if (phaseTimer >= 3.0f) { PerformSpecialAttack(); phaseTimer = 0; }
        break;
    case BossPhase::Phase2:
        if (phaseTimer >= 2.0f) { PerformDoubleAttack(); phaseTimer = 0; }
        break;
    case BossPhase::Phase3:
        if (phaseTimer >= 1.0f) { PerformRapidFire(); phaseTimer = 0; }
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