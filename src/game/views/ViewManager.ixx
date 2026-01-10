// ViewManager.ixx
export module StarSurvivor.Game.Views:ViewManager;

import <vector>;
import <memory>;
import <typeindex>;
import <concepts>;
import Framework;
import StarSurvivor.Components.GameStateComponent;
import :BaseView;
import :BackgroundView;
import :PauseView;
import :GameOverView;
import :HealthBarView;
import :EffectView;

// 视图管理器（单例模式）
export class ViewManager {
public:
    // 视图层级枚举
    enum class ViewLayer {
        Background = 0,    // 背景层
        Game = 1,          // 游戏层
        UI = 2,            // UI层
        Popup = 3,         // 弹窗层
        Effect = 4         // 效果层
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
    void RenderAllViews(WinRTGraphicsContext* context, ECS::Coordinator& coordinator, std::shared_ptr<GameStateComponent> gameState) {
        // 按层级顺序排序视图
        SortViewsByLayer();
        
        // 渲染所有可见视图
        for (auto& viewInfo : views) {
            if (viewInfo.view->IsVisible()) {
                // 渲染视图
                viewInfo.view->Render(context, coordinator);
            }
        }
    }
    
    // 添加自定义视图（指定层级）

    template <std::derived_from<BaseView> T>
    void AddView(std::shared_ptr<T> view, ViewLayer layer = ViewLayer::UI) {
        views.emplace_back(view, layer, typeid(T));
        view->Initialize();
        view->SetVisible(false);//默认不可见
    }
    
    // 移除视图
    void RemoveView(std::shared_ptr<BaseView> view) {
        for (auto it = views.begin(); it != views.end(); ++it) {
            if (it->view == view) {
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
    
private:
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
    
    // 视图列表
    std::vector<ViewInfo> views;
};