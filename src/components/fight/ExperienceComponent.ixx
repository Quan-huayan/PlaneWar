export module StarSurvivor.Components.ExperienceComponent;

import <string>;
import <functional>;
import <cmath>;
import Framework;

export class ExperienceComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Experience"; }
    void AddExperience(float amount) {
        current += amount;
        while (current >= required) LevelUp();
    }

    void LevelUp() {
        level++;
        current -= required;
        required = baseRequired * std::pow(1.2f, static_cast<float>(level - 1));
        if (onLevelUp) onLevelUp(level);
    }

    int level = 1;
    float current = 0;
    float required = 100.0f;
    float baseRequired = 100.0f;

    std::function<void(int)> onLevelUp;
};
