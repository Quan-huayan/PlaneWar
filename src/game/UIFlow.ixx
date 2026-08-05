// UIFlow.ixx — 具体游戏的 UI 状态枚举与迁移表配置
// 状态表：MainMenu→LevelSelect→Playing↔Paused、Playing→Upgrade→Playing、
//         Playing→GameOver/GameClear→重开或主菜单
export module StarSurvivor.UIFlow;

import std;
import GameFramework.UI.UIStateMachine;

// 游戏 UI 状态枚举
export enum class GameUIState : int {
    MainMenu = 0,
    LevelSelect = 1,
    Playing = 2,
    Paused = 3,
    Upgrade = 4,
    GameOver = 5,
    GameClear = 6,
};

// 构建并配置 UI 状态机（迁移表 + 各状态视图可见性）
export UIStateMachine BuildUIFlowStateMachine() {
    UIStateMachine machine;
    using S = GameUIState;

    // 迁移表
    machine.AddTransition(static_cast<int>(S::MainMenu), static_cast<int>(S::LevelSelect));
    machine.AddTransition(static_cast<int>(S::MainMenu), static_cast<int>(S::Playing));
    machine.AddTransition(static_cast<int>(S::LevelSelect), static_cast<int>(S::Playing));
    machine.AddTransition(static_cast<int>(S::LevelSelect), static_cast<int>(S::MainMenu));
    machine.AddTransition(static_cast<int>(S::Playing), static_cast<int>(S::Paused));
    machine.AddTransition(static_cast<int>(S::Playing), static_cast<int>(S::Upgrade));
    machine.AddTransition(static_cast<int>(S::Playing), static_cast<int>(S::GameOver));
    machine.AddTransition(static_cast<int>(S::Playing), static_cast<int>(S::GameClear));
    machine.AddTransition(static_cast<int>(S::Paused), static_cast<int>(S::Playing));
    machine.AddTransition(static_cast<int>(S::Upgrade), static_cast<int>(S::Playing));
    // 升级弹窗打开时游戏结束/通关：允许切到结束状态（结束优先）
    machine.AddTransition(static_cast<int>(S::Upgrade), static_cast<int>(S::GameOver));
    machine.AddTransition(static_cast<int>(S::Upgrade), static_cast<int>(S::GameClear));
    machine.AddTransition(static_cast<int>(S::GameOver), static_cast<int>(S::MainMenu));
    machine.AddTransition(static_cast<int>(S::GameOver), static_cast<int>(S::Playing));
    machine.AddTransition(static_cast<int>(S::GameClear), static_cast<int>(S::MainMenu));
    machine.AddTransition(static_cast<int>(S::GameClear), static_cast<int>(S::Playing));

    // 各状态视图可见性（视图名由场景在装配时对应）
    machine.SetViewVisibility(static_cast<int>(S::MainMenu), "Background", true);
    machine.SetViewVisibility(static_cast<int>(S::MainMenu), "GameStart", true);
    machine.SetViewVisibility(static_cast<int>(S::MainMenu), "Help", false);

    machine.SetViewVisibility(static_cast<int>(S::LevelSelect), "Background", true);
    machine.SetViewVisibility(static_cast<int>(S::LevelSelect), "LevelSelect", true);

    machine.SetViewVisibility(static_cast<int>(S::Playing), "HUD", true);

    // 弹窗态：HUD 保持可见 + 覆盖层弹窗（暂停/升级/结束为覆盖语义；
    // 游戏渲染通道（背景/世界/血条/特效）不归状态机管，由场景激活状态驱动）
    for (const char* view : {"HUD"}) {
        machine.SetViewVisibility(static_cast<int>(S::Paused), view, true);
        machine.SetViewVisibility(static_cast<int>(S::Upgrade), view, true);
        machine.SetViewVisibility(static_cast<int>(S::GameOver), view, true);
        machine.SetViewVisibility(static_cast<int>(S::GameClear), view, true);
    }
    machine.SetViewVisibility(static_cast<int>(S::Paused), "Pause", true);
    machine.SetViewVisibility(static_cast<int>(S::Upgrade), "Upgrade", true);
    machine.SetViewVisibility(static_cast<int>(S::GameOver), "GameOver", true);
    machine.SetViewVisibility(static_cast<int>(S::GameClear), "GameEnd", true);

    return machine;
}
