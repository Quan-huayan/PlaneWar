module StarSurvivor.Components.ParticleEffectComponent;

import StarSurvivor.Components.ParticleEffectComponent;

void ParticleEffectComponent::Update(float deltaTime) {
    duration -= deltaTime;
    if (duration <= 0.0f) {
        isActive = false;
        return;
    }
    
    for (auto it = particles.begin(); it != particles.end();) {
        Particle& particle = *it;
        particle.lifetime -= deltaTime;
        
        if (particle.lifetime <= 0.0f) {
            it = particles.erase(it);
        } else {
            particle.position.x += particle.velocity.x * deltaTime;
            particle.position.y += particle.velocity.y * deltaTime;
            particle.alpha = particle.lifetime / particle.maxLifetime;
            ++it;
        }
    }
}

void ParticleEffectComponent::AddParticle(const Particle& particle) {
    particles.push_back(particle);
}
