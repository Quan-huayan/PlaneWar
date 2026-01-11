module;

#include "../../pch.h"

export module StarSurvivor.Systems.Magic.MagicSystem;

import <string>;
import <unordered_map>;

export class MagicSystem {
public:
    enum class MagicType {
        Elemental,    // 元素魔法
        SpaceTime,    // 时空魔法
        LifeForce,    // 生命魔法
        Arcane,       // 奥术魔法
        Shadow,       // 暗影魔法
        Light         // 光明魔法
    };

    MagicType type;
    std::string name;
    std::string description;
    int level = 1;
    int experience = 0;
    int maxExperience = 100;
    
    struct Effect {
        std::string name;
        float value;
    };
    
    std::unordered_map<std::string, Effect> effects;

    MagicSystem(MagicType type) : type(type) {
        switch (type) {
        case MagicType::Elemental:
            name = "元素魔法";
            description = "掌控自然界元素的力量";
            effects["damage"] = {"伤害", 10.0f};
            effects["defense"] = {"防御", 5.0f};
            break;
        case MagicType::SpaceTime:
            name = "时空魔法";
            description = "操控时间和空间的力量";
            effects["speed"] = {"速度", 15.0f};
            effects["luck"] = {"幸运", 10.0f};
            break;
        case MagicType::LifeForce:
            name = "生命魔法";
            description = "掌控生命能量的力量";
            effects["healing"] = {"治疗", 15.0f};
            effects["vitality"] = {"活力", 10.0f};
            break;
        case MagicType::Arcane:
            name = "奥术魔法";
            description = "古老神秘的魔法力量";
            effects["intelligence"] = {"智力", 20.0f};
            effects["mana"] = {"法力", 15.0f};
            break;
        case MagicType::Shadow:
            name = "暗影魔法";
            description = "来自黑暗的神秘力量";
            effects["stealth"] = {" stealth", 15.0f};
            effects["critical"] = {"暴击", 10.0f};
            break;
        case MagicType::Light:
            name = "光明魔法";
            description = "神圣纯净的魔法力量";
            effects["holyDamage"] = {"神圣伤害", 15.0f};
            effects["purification"] = {"净化", 10.0f};
            break;
        }
    }

    void AddExperience(int amount) {
        experience += amount;
        if (experience >= maxExperience) {
            LevelUp();
        }
    }

    void LevelUp() {
        level++;
        experience -= maxExperience;
        maxExperience = static_cast<int>(maxExperience * 1.5f);
        
        // 升级时提升效果
        for (auto& [key, effect] : effects) {
            effect.value *= 1.1f;
        }
    }

    float GetEffectValue(const std::string& effectName) const {
        auto it = effects.find(effectName);
        if (it != effects.end()) {
            return it->second.value;
        }
        return 0.0f;
    }
};