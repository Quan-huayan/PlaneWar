export module StarSurvivor.Events;

import Framework.ECS;
import Framework.Graphics;
import StarSurvivor.Components.CollisionComponent;

// 碰撞事件
export class CollisionEvent : public ECS::Event {
public:
    ECS::EntityID otherEntity;
    std::shared_ptr<CollisionComponent> collider1 = nullptr;
    std::shared_ptr<CollisionComponent> collider2 = nullptr;
    
    CollisionEvent(ECS::EntityID other, std::shared_ptr<CollisionComponent> collider1, std::shared_ptr<CollisionComponent> collider2)
        : otherEntity(other), collider1(collider1), collider2(collider2) {}
    
    constexpr std::string GetName() const override { return "CollisionEvent"; }
};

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

// 按键事件
export class KeyPressEvent : public ECS::Event {
public:
    int keyCode;
    bool pressed;
    
    KeyPressEvent(int code, bool isPressed) : keyCode(code), pressed(isPressed) {}

    constexpr std::string GetName() const override { return "KeyPressEvent"; }
};

// 按键输入事件（按下再松开）
export class KeyInputEvent : public ECS::Event {
public:
    int keyCode;
    
    KeyInputEvent(int code) : keyCode(code) {}

    constexpr std::string GetName() const override { return "KeyInputEvent"; }
};

// 鼠标按下事件
export class MouseClickEvent : public ECS::Event {
public:
    int x;
    int y;
    int button;
    
    MouseClickEvent(int mouseX, int mouseY, int mouseButton) : x(mouseX), y(mouseY), button(mouseButton) {}

    constexpr std::string GetName() const override { return "MouseClickEvent"; }
};

export class MouseMoveEvent : public ECS::Event {
public:
    int x;
    int y;
    
    MouseMoveEvent(int mouseX, int mouseY) : x(mouseX), y(mouseY) {}

    constexpr std::string GetName() const override { return "MouseMoveEvent"; }
};

// 鼠标移入事件
export class MouseEnterEvent : public ECS::Event {
public:
    int x;
    int y;
    
    MouseEnterEvent(int mouseX, int mouseY) : x(mouseX), y(mouseY) {}

    constexpr std::string GetName() const override { return "MouseEnterEvent"; }
};

// 鼠标移出事件
export class MouseLeaveEvent : public ECS::Event {
public:
    int x;
    int y;
    
    MouseLeaveEvent(int mouseX, int mouseY) : x(mouseX), y(mouseY) {}

    constexpr std::string GetName() const override { return "MouseLeaveEvent"; }
};

// 渲染准备事件
export class RenderPrepareEvent : public ECS::Event {
public:
    WinRTGraphicsContext *context;
    RenderPrepareEvent(WinRTGraphicsContext *p) : context(p) {}
    
    constexpr std::string GetName() const override { return "RenderPrepareEvent"; }
};

// 渲染准备事件
export class BossDefeatedEvent : public ECS::Event {
public:
    BossDefeatedEvent() {}
    
    constexpr std::string GetName() const override { return "BossDefeatedEvent"; }
};