// UIState.ixx — UI 状态抽象基类
// 具体游戏继承并注册到 UISystem（RegisterState），UISystem 每帧协调 Update 刷新；
// 视图经 UISystem::GetState<T>() 读取具体状态，框架不感知具体状态结构
export module GameFramework.UI.UIState;

import std;

export class UIState {
public:
    virtual ~UIState() = default;

    // 每帧刷新钩子（由 UISystem::Update 协调调用；游戏层状态在此从 ECS 世界收集连续量）
    virtual void Update(float deltaTime) {}
};
