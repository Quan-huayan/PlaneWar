// UIStateMachine.ixx — 通用 UI 状态机（状态/迁移表/可见集）
// 状态用 int 表示，具体层的 UIFlow 配置枚举与迁移表
// 离散 UI 状态（暂停/升级/结束/菜单）经状态机驱动，视图可见性由 ComputeVisibleSet 决定
export module GameFramework.UI.UIStateMachine;

import std;

// 通用 UI 状态机
export class UIStateMachine {
public:
    using State = int;
    static constexpr State InvalidState = -1;

    // 注册合法迁移（from → to）
    void AddTransition(State from, State to) {
        transitions_[from].push_back(to);
    }

    // 设置某状态下的视图可见性（viewName → visible）
    void SetViewVisibility(State state, const std::string& viewName, bool visible) {
        visibility_[state][viewName] = visible;
    }

    // 投递状态迁移：非法迁移拒绝并返回 false
    bool TransitionTo(State to) {
        if (currentState_ == InvalidState) {
            currentState_ = to;  // 初始状态直接进入
            return true;
        }
        auto it = transitions_.find(currentState_);
        if (it == transitions_.end()) return false;
        if (std::find(it->second.begin(), it->second.end(), to) == it->second.end()) {
            return false;  // 非法迁移拒绝
        }
        currentState_ = to;
        return true;
    }

    State GetState() const { return currentState_; }

    // 当前状态的可见视图名集合（未配置的视图视为不可见）
    std::vector<std::string> ComputeVisibleSet() const {
        std::vector<std::string> result;
        auto it = visibility_.find(currentState_);
        if (it == visibility_.end()) return result;
        for (const auto& [viewName, visible] : it->second) {
            if (visible) result.push_back(viewName);
        }
        return result;
    }

    // 重放可见集：将可见集应用到回调（场景用回调设置视图可见性）
    template<typename F>
    void Refresh(F&& applyVisible) const {
        applyVisible(ComputeVisibleSet());
    }

private:
    State currentState_ = InvalidState;
    std::unordered_map<State, std::vector<State>> transitions_;
    std::unordered_map<State, std::unordered_map<std::string, bool>> visibility_;
};
