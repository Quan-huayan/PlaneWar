export module StarSurvivor.Components.ParticleEffectComponent;

import <vector>;
import <string>;

import Framework;
import Utils;

struct Particle {
    PointF position;
    PointF velocity;
    ColorF color;
    float size;
    float lifetime;
    float maxLifetime;
    float alpha;
};

export class ParticleEffectComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "ParticleEffect"; };
    
    void Update(float deltaTime);
    void AddParticle(const Particle& particle);
    
    std::vector<Particle> particles;
    float duration = 1.0f;
    float maxDuration = 1.0f;
    bool isActive = true;
};
