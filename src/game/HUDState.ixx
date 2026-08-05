// HUDState.ixx — 游戏层 HUD 连续量快照（继承框架 UIState）
// 注册到 UISystem（RegisterState）后每帧由 UISystem 协调 Update 刷新；
// 视图经 UISystem::GetState<HUDState>() 读取，不直接碰 ECS
export module StarSurvivor.HUDState;

import std;

import Framework;
import GameFramework;
import GameFramework.UI.UIState;
import GameFramework.Components.GameStateComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;

// HUD 连续量快照
export struct HUDState : public UIState {
    // 游戏状态
    float score = 0.0f;
    float gameTime = 0.0f;
    float difficulty = 1.0f;

    // 玩家属性
    float healthCurrent = 0.0f;
    float healthMax = 0.0f;
    float energyCurrent = 0.0f;
    float energyMax = 0.0f;

    // 冷却
    float specialCooldown = 0.0f;
    float specialCooldownTime = 1.0f;
    float magicCooldown = 0.0f;
    float magicCooldownTime = 1.0f;
    float weaponCooldown = 0.0f;
    float weaponFireRate = 1.0f;

    // 每帧刷新（由 UISystem 协调调用）：从 ECS 世界收集连续量
    void Update(float deltaTime) override {
        auto& coordinator = ECS::GetCoordinator();

        // 游戏状态（分数/时间/难度）
        auto gameStates = coordinator.GetEntitiesWithComponents<GameStateComponent>();
        if (!gameStates.empty()) {
            auto gameState = coordinator.GetComponent<GameStateComponent>(gameStates[0]);
            if (gameState) {
                score = static_cast<float>(gameState->score);
                gameTime = gameState->gameTime;
                difficulty = gameState->difficulty;
            }
        }

        // 玩家属性（血量/能量/冷却）
        auto players = coordinator.GetEntitiesWithComponents<PlayerShipComponent, PropertyComponent>();
        if (!players.empty()) {
            auto property = coordinator.GetComponent<PropertyComponent>(players[0]);
            if (property) {
                if (property->HasProperty(PropertyType::Health)) {
                    healthCurrent = property->GetCurrentValue(PropertyType::Health);
                    healthMax = property->GetMaxValue(PropertyType::Health);
                }
                if (property->HasProperty(PropertyType::Energy)) {
                    energyCurrent = property->GetCurrentValue(PropertyType::Energy);
                    energyMax = property->GetMaxValue(PropertyType::Energy);
                }
            }

            auto playerShip = coordinator.GetComponent<PlayerShipComponent>(players[0]);
            if (playerShip) {
                specialCooldown = playerShip->GetSpecialCooldown();
                specialCooldownTime = playerShip->GetSpecialCooldownTime();
                magicCooldown = playerShip->GetMagicCooldown();
                magicCooldownTime = playerShip->GetMagicCooldownTime();
                weaponFireRate = playerShip->GetFireRate();
                weaponCooldown = 1.0f / weaponFireRate - playerShip->GetLastShotTime();
                if (weaponCooldown < 0.0f) weaponCooldown = 0.0f;
            }
        }
    }
};
