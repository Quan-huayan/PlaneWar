module;

#include "../../pch.h"

export module StarSurvivor.Systems.Magic.MagicManager;

import <unordered_map>;
import <memory>;
import StarSurvivor.Systems.Magic.MagicSystem;

export class MagicManager {
public:
    static MagicManager& GetInstance() {
        static MagicManager instance;
        return instance;
    }

    void Initialize() {
        magicSystems[MagicSystem::MagicType::Elemental] = std::make_unique<MagicSystem>(MagicSystem::MagicType::Elemental);
        magicSystems[MagicSystem::MagicType::SpaceTime] = std::make_unique<MagicSystem>(MagicSystem::MagicType::SpaceTime);
        magicSystems[MagicSystem::MagicType::LifeForce] = std::make_unique<MagicSystem>(MagicSystem::MagicType::LifeForce);
        magicSystems[MagicSystem::MagicType::Arcane] = std::make_unique<MagicSystem>(MagicSystem::MagicType::Arcane);
        magicSystems[MagicSystem::MagicType::Shadow] = std::make_unique<MagicSystem>(MagicSystem::MagicType::Shadow);
        magicSystems[MagicSystem::MagicType::Light] = std::make_unique<MagicSystem>(MagicSystem::MagicType::Light);
    }

    MagicSystem* GetMagicSystem(MagicSystem::MagicType type) {
        auto it = magicSystems.find(type);
        if (it != magicSystems.end()) {
            return it->second.get();
        }
        return nullptr;
    }

    void AddExperience(MagicSystem::MagicType type, int amount) {
        MagicSystem* system = GetMagicSystem(type);
        if (system) {
            system->AddExperience(amount);
        }
    }

    int GetLevel(MagicSystem::MagicType type) {
        MagicSystem* system = GetMagicSystem(type);
        if (system) {
            return system->level;
        }
        return 0;
    }

    float GetEffectValue(MagicSystem::MagicType type, const std::string& effectName) {
        MagicSystem* system = GetMagicSystem(type);
        if (system) {
            return system->GetEffectValue(effectName);
        }
        return 0.0f;
    }

private:
    MagicManager() {}
    MagicManager(const MagicManager&) = delete;
    MagicManager& operator=(const MagicManager&) = delete;

    std::unordered_map<MagicSystem::MagicType, std::unique_ptr<MagicSystem>> magicSystems;
};