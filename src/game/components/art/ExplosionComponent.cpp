module StarSurvivor.Components.ExplosionComponent;

import StarSurvivor.Events;

// ExplosionComponent definitions

void ExplosionComponent::Update(float deltaTime) {
    duration -= deltaTime;
    if (duration <= 0) {
        // DeferDestroy：立即失活 + 帧末统一销毁（不经事件）
        ECS::GetCoordinator().DeferDestroy(entityID);
    }

    currentSize += growthRate * deltaTime;
    if (sprite) {
        sprite->SetSize(currentSize, currentSize);
        float alpha = duration / maxDuration;
        sprite->SetColor(ColorF(1.0f, 0.6f, 0.2f, alpha));
    }
}