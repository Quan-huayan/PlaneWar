// HUDState.ixx — 通用 HUD 快照（连续量）
// UI 视图只读此快照，不直接碰 ECS；快照由具体层的 UIStateCollector 填充
export module GameFramework.UI.HUDState;

import std;

// HUD 连续量快照
export struct HUDState {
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
};
