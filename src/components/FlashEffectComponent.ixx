export module StarSurvivor.Components.FlashEffectComponent;

import <string>;

import Utils;
import Framework;

export class FlashEffectComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "FlashEffect"; };
    
    void Update(float deltaTime);
    
    ColorF color = ColorF::FromRGB(255, 255, 255);
    float duration = 0.2f;
    float maxDuration = 0.2f;
    float intensity = 1.0f;
    float size = 64.0f;
    bool isActive = true;
};
