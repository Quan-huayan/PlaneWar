// UIEventBus.ixx — 独立于游戏事件系统的 UI 事件总线（轻量类型化）
// 视图只发 UI 事件，不直接操作游戏事件系统；UISystem 作为中间层桥接转发
// 订阅者生命周期与应用一致（游戏层启动时一次性注册），无需取消机制
export module GameFramework.UI.UIEventBus;

import std;

export class UIEventBus {
public:
    static UIEventBus& GetInstance() {
        static UIEventBus instance;
        return instance;
    }

    // 类型化订阅
    template<typename TEvent, typename F>
    void Subscribe(F&& handler) {
        std::scoped_lock<std::recursive_mutex> lock(mutex);
        handlers[typeid(TEvent)].push_back(
            [h = std::forward<F>(handler)](const std::any& event) {
                h(std::any_cast<const TEvent&>(event));
            });
    }

    // 类型化分发（复制处理器列表再分发：处理器内可安全修改订阅表）
    template<typename TEvent>
    void Emit(const TEvent& event) {
        std::scoped_lock<std::recursive_mutex> lock(mutex);
        auto it = handlers.find(typeid(TEvent));
        if (it == handlers.end()) return;
        auto list = it->second;
        std::any anyEvent = event;
        for (auto& h : list) {
            h(anyEvent);
        }
    }

private:
    using Handler = std::function<void(const std::any&)>;
    std::unordered_map<std::type_index, std::vector<Handler>> handlers;
    mutable std::recursive_mutex mutex;
};
