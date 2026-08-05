export module StarSurvivor.Events;

import std;

import Utils;
import Framework.ECS;
import Framework.Graphics;
export import GameFramework.Input.Events;  // 通用输入事件（键鼠）由游戏框架层提供
export import GameFramework.Physics.Events;  // 通用碰撞事件由游戏框架层提供

// 实体销毁事件
export class EntityDestroyedEvent : public ECS::Event {
public:
    EntityDestroyedEvent() {}

    constexpr std::string GetName() const override { return "EntityDestroyedEvent"; }
};

// 游戏开始事件
export class GameStartEvent : public ECS::Event {
public:
    GameStartEvent(int l = 0) : level(l) {}

    constexpr std::string GetName() const override { return "GameStartEvent"; }
    int level;
};

// 游戏暂停事件
export class GamePauseEvent : public ECS::Event {
public:
    bool isPaused;
    
    GamePauseEvent(bool paused) : isPaused(paused) {}

    constexpr std::string GetName() const override { return "GamePauseEvent"; }
};

// 游戏结束事件
export class GameOverEvent : public ECS::Event {
public:
    int score;
    
    GameOverEvent(int finalScore) : score(finalScore) {}
    
    constexpr std::string GetName() const override { return "GameOverEvent"; }
};

// 游戏通关事件
export class GameClearEvent : public ECS::Event {
public:
    int level;
    
    GameClearEvent(int l = 0) : level(l) {}
    
    constexpr std::string GetName() const override { return "GameClearEvent"; }
};

// 游戏重置事件
export class GameResetEvent : public ECS::Event {
public:
    GameResetEvent() {}

    constexpr std::string GetName() const override { return "GameResetEvent"; }
};

// 返回主菜单事件
export class ReturnToMainMenuEvent : public ECS::Event {
public:
    ReturnToMainMenuEvent() {}
    
    constexpr std::string GetName() const override { return "ReturnToMainMenuEvent"; }
};

// 选择升级事件
export class UpgradeSelectEvent : public ECS::Event {
public:
    int upgradeIndex;
    
    UpgradeSelectEvent(int index) : upgradeIndex(index) {}

    constexpr std::string GetName() const override { return "UpgradeSelectEvent"; }
};

// 场景切换事件
export class SceneChangeEvent : public ECS::Event {
public:
    std::string sceneName;
    
    SceneChangeEvent(const std::string& name) : sceneName(name) {}

    constexpr std::string GetName() const override { return "SceneChangeEvent"; }
};

// 渲染准备事件
export class RenderPrepareEvent : public ECS::Event {
public:
    observer_ptr<WinRTGraphicsContext> context;
    RenderPrepareEvent(WinRTGraphicsContext* p) : context(p) {}
    
    constexpr std::string GetName() const override { return "RenderPrepareEvent"; }
};

// 渲染准备事件
export class BossDefeatedEvent : public ECS::Event {
public:
    BossDefeatedEvent() {}
    
    constexpr std::string GetName() const override { return "BossDefeatedEvent"; }
};