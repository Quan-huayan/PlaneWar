module StarSurvivor.Components.ExplosionComponent;

import StarSurvivor.Events;

// ExplosionComponent definitions

void ExplosionComponent::Update(float deltaTime) {
    duration -= deltaTime;
    if (duration <= 0) {
        ECS::GetCoordinator().GetEventManager().Emit<EntityDestroyedEvent>(entityID);
    }

    currentSize += growthRate * deltaTime;
    if (sprite) {
        sprite->SetSize(currentSize, currentSize);
        float alpha = duration / maxDuration;
        sprite->SetColor(ColorF(1.0f, 0.6f, 0.2f, alpha));
    }
}