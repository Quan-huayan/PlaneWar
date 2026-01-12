export module StarSurvivor.Game.Views.EffectView;

import <vector>;
import Framework;
import StarSurvivor.Components.ExplosionComponent;
import StarSurvivor.Components.ParticleEffectComponent;
import StarSurvivor.Components.FlashEffectComponent;
import StarSurvivor.Components.TransformComponent;

import StarSurvivor.Game.Views.BaseView;

export class EffectView : public BaseView {
public:
    void Initialize() override {
        SetVisible(true);
    }
    
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        RenderExplosions(context, coordinator);
        RenderParticleEffects(context, coordinator);
        RenderFlashEffects(context, coordinator);
        
        // 渲染子视图
        for (auto& child : GetChildren()) {
            if (child->IsVisible()) {
                child->Render(context, coordinator);
            }
        }
    }
    
private:
    void RenderExplosions(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) {
        auto entities = coordinator.GetEntitiesWithComponents<ExplosionComponent, TransformComponent>();
        for (auto entity : entities) {
            auto explosion = coordinator.GetComponent<ExplosionComponent>(entity);
            auto transform = coordinator.GetComponent<TransformComponent>(entity);
            
            if (!explosion || !transform) continue;
            if (explosion->duration <= 0.0f) continue;
            
            float progress = 1.0f - (explosion->duration / explosion->maxDuration);
            float currentSize = explosion->currentSize + explosion->growthRate * progress;
            
            context->FillCircle(transform->position, currentSize, ColorF(1.0f, 0.647f, 0.0f, 1.0f - progress));
            context->DrawCircle(transform->position, currentSize, ColorF(1.0f, 1.0f, 1.0f, 1.0f - progress), 2.0f);
        }
    }
    
    void RenderParticleEffects(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) {
        auto entities = coordinator.GetEntitiesWithComponents<ParticleEffectComponent, TransformComponent>();
        for (auto entity : entities) {
            auto particleEffect = coordinator.GetComponent<ParticleEffectComponent>(entity);
            auto transform = coordinator.GetComponent<TransformComponent>(entity);
            
            if (!particleEffect || !transform) continue;
            if (!particleEffect->isActive) continue;
            
            for (const auto& particle : particleEffect->particles) {
                if (particle.lifetime <= 0.0f) continue;
                
                PointF pos = transform->position;
                pos.x += particle.position.x;
                pos.y += particle.position.y;
                
                ColorF color = particle.color;
                color.a = particle.alpha;
                
                context->FillCircle(pos, particle.size, color);
            }
        }
    }
    
    void RenderFlashEffects(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) {
        auto entities = coordinator.GetEntitiesWithComponents<FlashEffectComponent, TransformComponent>();
        for (auto entity : entities) {
            auto flashEffect = coordinator.GetComponent<FlashEffectComponent>(entity);
            auto transform = coordinator.GetComponent<TransformComponent>(entity);
            
            if (!flashEffect || !transform) continue;
            if (!flashEffect->isActive) continue;
            
            ColorF color = flashEffect->color;
            color.a = flashEffect->intensity;
            
            context->FillCircle(transform->position, flashEffect->size * flashEffect->intensity, color);
        }
    }
};
