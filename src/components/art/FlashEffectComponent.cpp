module StarSurvivor.Components.FlashEffectComponent;

import StarSurvivor.Components.FlashEffectComponent;

void FlashEffectComponent::Update(float deltaTime) {
    duration -= deltaTime;
    if (duration <= 0.0f) {
        isActive = false;
        return;
    }
    
    intensity = duration / maxDuration;
}
