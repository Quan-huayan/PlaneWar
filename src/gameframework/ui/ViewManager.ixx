// ViewManager.ixx
export module GameFramework.UI.Views.ViewManager;
import GameFramework.UI.HUDState;

import std;

import Utils;
import Logger;
import Framework;
import GameFramework.UI.Views.BaseView;

// 视图管理器（单例模式）
// 视图按类型全局单例注册（每种视图类型最多一个实例）；
// 场景持有共享指针，场景销毁时移除自己独占的视图类型
export class ViewManager {
public:
    // 视图层级枚举
    // 游戏渲染（背景/世界/血条/特效）已收编进 GameRenderPass，不再作为 UI 视图
    enum class ViewLayer {
        UI = 0,            // UI层
        Popup = 1          // 弹窗层
    };

    // 视图信息结构体，包含视图指针和层级信息
    struct ViewInfo {
        std::type_index viewType;
        std::shared_ptr<BaseView> view;
        ViewLayer layer;

        ViewInfo(std::shared_ptr<BaseView> v, ViewLayer l, std::type_index typeId = typeid(void))
            : view(v), layer(l), viewType(typeId) {}
    };

    // 获取单例实例
    static ViewManager& GetInstance() {
        static ViewManager instance;
        return instance;
    }

    // 初始化视图管理器
    void Initialize() {}

    // 渲染所有视图
    void RenderAllViews(WinRTGraphicsContext* context, ECS::Coordinator& coordinator, const HUDState& hudState) {
        // 按层级顺序排序视图
        SortViewsByLayer();

        // 渲染所有可见视图
        for (auto& viewInfo : views) {
            if (viewInfo.view->IsVisible()) {
                // 渲染视图
                viewInfo.view->Render(context, coordinator, hudState);
            }
        }
    }

    // 注册视图（按类型去重：已注册则返回现有实例）
    template <std::derived_from<BaseView> T, typename... Args>
    std::shared_ptr<T> RegisterView(ViewLayer layer = ViewLayer::UI, Args&&... args) {
        // 先尝试获取已注册的同类型视图
        if (auto existing = GetView<T>()) {
            return existing;
        }

        // 不存在则创建新视图并注册
        auto viewNew = std::make_shared<T>(std::forward<Args>(args)...);
        auto viewNewInput = std::static_pointer_cast<BaseView>(viewNew);
        views.emplace_back(viewNewInput, layer, typeid(T));
        viewNew->Initialize();
        viewNew->SetVisible(false); // 默认不可见
        return std::move(viewNew);
    }

    // 添加自定义视图（指定层级）
    template <std::derived_from<BaseView> T>
    void AddView(std::shared_ptr<T> view, ViewLayer layer = ViewLayer::UI) {
        views.emplace_back(view, layer, typeid(T));
        view->Initialize();
        view->SetVisible(false);//默认不可见
    }

    // 移除指定视图
    void RemoveView(std::shared_ptr<BaseView> view) {
        for (auto it = views.begin(); it != views.end(); ++it) {
            if (it->view == view) {
                views.erase(it);
                break;
            }
        }
    }

    // 按类型移除视图
    template<std::derived_from<BaseView> T>
    void RemoveViewByType() {
        for (auto it = views.begin(); it != views.end(); ++it) {
            if (it->viewType == typeid(T)) {
                views.erase(it);
                break;
            }
        }
    }

    // 清空所有视图
    void ClearAllViews() {
        views.clear();
    }

    // 获取视图数量
    size_t GetViewCount() const {
        return views.size();
    }

    // 获取所有视图
    const std::vector<ViewInfo>& GetAllViews() const {
        return views;
    }

    // 获取特定类型的视图
    template<std::derived_from<BaseView> T>
    std::shared_ptr<T> GetView() const {
        for (auto& viewInfo : views) {
            if (viewInfo.viewType == typeid(T)) {
                return std::dynamic_pointer_cast<T>(viewInfo.view);
            }
        }
        return nullptr;
    }

    // 设置视图层级
    void SetViewLayer(std::shared_ptr<BaseView> view, ViewLayer layer) {
        for (auto& viewInfo : views) {
            if (viewInfo.view == view) {
                viewInfo.layer = layer;
                break;
            }
        }
    }

    // 获取视图层级
    ViewLayer GetViewLayer(std::shared_ptr<BaseView> view) const {
        for (const auto& viewInfo : views) {
            if (viewInfo.view == view) {
                return viewInfo.layer;
            }
        }
        return ViewLayer::UI; // 默认返回UI层
    }

    // 处理窗口大小变化
    void Resize(int width, int height) {
        size.width = width;
        size.height = height;
        for (auto& viewInfo : views) {
            viewInfo.view->Resize(width, height);
        }
    }

    void Resize()
    {
        for (auto& viewInfo : views) {
            viewInfo.view->Resize(size.width, size.height);
        }
    }

private:
    SizeF size = {0,0};
    // 私有构造函数（单例模式）
    ViewManager() = default;

    // 禁止拷贝和移动
    ViewManager(const ViewManager&) = delete;
    ViewManager& operator=(const ViewManager&) = delete;
    ViewManager(ViewManager&&) = delete;
    ViewManager& operator=(ViewManager&&) = delete;

    // 按层级顺序排序视图
    void SortViewsByLayer() {
        std::sort(views.begin(), views.end(),
            [](const ViewInfo& a, const ViewInfo& b) {
                return a.layer < b.layer;
            });
    }

    // 视图列表（按类型去重，单实例）
    std::vector<ViewInfo> views;
};
