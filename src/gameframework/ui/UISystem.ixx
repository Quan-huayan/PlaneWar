// UISystem.ixx — UI 系统（ECS 系统：UI 状态协调 + 视图渲染 + 鼠标事件路由）
// 状态机制：具体游戏注册 UIState 派生实例（RegisterState），UISystem 每帧协调其 Update 刷新；
// 视图经 GetState<T>() 读取具体状态，框架不感知具体状态结构
export module GameFramework.UI.UISystem;

import std;

import Framework;
import GameFramework.UI.UIState;
import GameFramework.UI.UIEventBus;
import GameFramework.UI.Views.BaseView;
import GameFramework.UI.Views.ViewManager;

// UI系统
export class UISystem : public ECS::System {
public:
    void Initialize() override;
    void Update(float deltaTime) override;

    // 状态注册机制：具体游戏注册状态实例（按类型去重），UISystem 每帧协调其 Update 刷新
    template<std::derived_from<UIState> T>
    void RegisterState(std::shared_ptr<T> state) {
        if (state) states[typeid(T)] = std::static_pointer_cast<UIState>(state);
    }

    // 视图读取具体状态（未注册返回 nullptr）
    template<std::derived_from<UIState> T>
    std::shared_ptr<T> GetState() const {
        auto it = states.find(typeid(T));
        if (it != states.end()) return std::static_pointer_cast<T>(it->second);
        return nullptr;
    }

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

    // 已注册状态（类型 → 实例；UISystem 每帧协调 Update）
    std::unordered_map<std::type_index, std::shared_ptr<UIState>> states;
};
