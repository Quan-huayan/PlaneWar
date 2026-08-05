// UIStateCollector.ixx — HUD 快照收集（唯一允许读 ECS 的 UI 相关模块）
// 每帧从 ECS 世界收集连续量进 HUDState 快照，视图只读快照
export module StarSurvivor.UIStateCollector;

import std;

import Framework;
import GameFramework;
import GameFramework.UI.HUDState;
import GameFramework.Components.GameStateComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;

// 快照收集器
export class UIStateCollector {
public:
    // 从 ECS 世界收集 HUD 连续量
    static HUDState Collect() {
        HUDState state;
        auto& coordinator = ECS::GetCoordinator();

        // 游戏状态（分数/时间/难度）
        auto gameStates = coordinator.GetEntitiesWithComponents<GameStateComponent>();
        if (!gameStates.empty()) {
            auto gameState = coordinator.GetComponent<GameStateComponent>(gameStates[0]);
            if (gameState) {
                state.score = static_cast<float>(gameState->score);
                state.gameTime = gameState->gameTime;
                state.difficulty = gameState->difficulty;
            }
        }

        // 玩家属性（血量/能量）
        auto players = coordinator.GetEntitiesWithComponents<PlayerShipComponent, PropertyComponent>();
        if (!players.empty()) {
            auto property = coordinator.GetComponent<PropertyComponent>(players[0]);
            if (property) {
                if (property->HasProperty(PropertyType::Health)) {
                    state.healthCurrent = property->GetCurrentValue(PropertyType::Health);
                    state.healthMax = property->GetMaxValue(PropertyType::Health);
                }
                if (property->HasProperty(PropertyType::Energy)) {
                    state.energyCurrent = property->GetCurrentValue(PropertyType::Energy);
                    state.energyMax = property->GetMaxValue(PropertyType::Energy);
                }
            }

            auto playerShip = coordinator.GetComponent<PlayerShipComponent>(players[0]);
            if (playerShip) {
                state.specialCooldown = playerShip->GetSpecialCooldown();
                state.specialCooldownTime = playerShip->GetSpecialCooldownTime();
                state.magicCooldown = playerShip->GetMagicCooldown();
                state.magicCooldownTime = playerShip->GetMagicCooldownTime();
                state.weaponFireRate = playerShip->GetFireRate();
                state.weaponCooldown = 1.0f / state.weaponFireRate - playerShip->GetLastShotTime();
                if (state.weaponCooldown < 0.0f) state.weaponCooldown = 0.0f;
            }
        }

        return state;
    }
};
