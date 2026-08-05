// UISystem.ixx — UI 系统（ECS 系统：HUD 快照 + 视图渲染 + 鼠标事件路由）
// HUD 快照收集由具体游戏注入（SetHUDStateCollector），视图只读快照不直接碰 ECS
export module GameFramework.UI.UISystem;

import std;

import Framework;
import GameFramework.UI.HUDState;
import GameFramework.UI.UIEventBus;
import GameFramework.UI.Views.BaseView;
import GameFramework.UI.Views.ViewManager;

// UI系统
export class UISystem : public ECS::System {
public:
    void Initialize() override;
    void Update(float deltaTime) override;

    // HUD 快照收集器（具体游戏注入；每帧调用一次填充 hudState）
    using HUDStateCollector = std::function<HUDState()>;
    void SetHUDStateCollector(HUDStateCollector collector);

    // 当前帧的 HUD 快照（每帧由收集器填充，视图只读）
    const HUDState& GetHUDState() const { return hudState; }
    void Show(WinRTGraphicsContext *context);

    // UI 事件 → 游戏事件的中间桥接（模板在具体游戏层实例化，本框架无需知道游戏事件类型）：
    // 订阅类型化 UI 事件，触发 gameAction（游戏层 lambda 内 Emit 对应游戏事件）
    template<typename TUIEvent, typename F>
    void BridgeUIEventToGame(F&& gameAction) {
        UIEventBus::GetInstance().Subscribe<TUIEvent>(
            [g = std::forward<F>(gameAction)](const TUIEvent&) { g(); });
    }

    // 动态管理视图的方法
    void AddView(std::shared_ptr<BaseView> view);
    void RemoveView(std::shared_ptr<BaseView> view);
    void ClearAllViews();
    size_t GetViewCount() const;

    // 鼠标事件处理方法
    void HandleMouseClick(float x, float y, int button);
    void HandleMouseMove(float x, float y);
    void HandleMouseRelease(float x, float y, int button);

private:
    // 记录当前鼠标所在的视图
    std::shared_ptr<BaseView> currentMouseView = nullptr;
    HUDState hudState;
    HUDStateCollector hudStateCollector;
};
