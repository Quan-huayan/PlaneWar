// ViewManager.ixx
export module StarSurvivor.Game.Views.ViewManager;

import <vector>;
import <memory>;
import <typeindex>;
import <concepts>;
import <unordered_map>;
import <string>;
import Utils;
import Logger;
import Framework;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Game.Views.BaseView;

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
    
    // 为场景注册视图（如果已存在则获取，不存在则创建）
    template <std::derived_from<BaseView> T, typename... Args>
    std::shared_ptr<T> RegisterViewForScene(const std::string& sceneName, ViewLayer layer = ViewLayer::UI, Args&&... args) {
        // 判断是否已经注册，未注册的注册
        if(auto sceneRegistration = sceneRegistrations.find(sceneName); sceneRegistration == sceneRegistrations.end())
        {
            sceneRegistrations.insert({sceneName, {typeid(T)}});
        }
        else if(auto viewRegistration = std::find(sceneRegistration -> second.begin(), sceneRegistration -> second.end(), typeid(T)); viewRegistration == sceneRegistration -> second.end())
        {
            sceneRegistration -> second.push_back(typeid(T));
        }

        // 先尝试获取已注册的视图
        auto viewRegistration = viewRegistrations.find(typeid(T));
        if (viewRegistration != viewRegistrations.end()) {
            return std::dynamic_pointer_cast<T>(views[viewRegistration->second].view);
        }
        
        // 如果不存在，则创建新视图并注册视图
        auto viewNew = std::make_shared<T>(std::forward<Args>(args)...);
        auto viewNewInput = std::static_pointer_cast<BaseView>(viewNew);
        views.emplace_back(viewNewInput, layer, typeid(T));
        viewRegistrations.insert({typeid(T), views.size()-1});
        viewNew->Initialize();
        viewNew->SetVisible(false); // 默认不可见
        return std::move(viewNew);
    }
    
    // 为场景批量注销视图
    void UnregisterViewsForScene(const std::string& sceneName) {
        // 先消除注册信息
        for (auto it = sceneRegistrations.begin(); it != sceneRegistrations.end();) {
            if (it->first == sceneName) {
                it = sceneRegistrations.erase(it);
            } else {
                ++it;
            }
        }

        CleanViews();
    }

    //根据注册信息清理视图
    void CleanViews()
    {
        viewRegistrations.clear(); // 有View销毁，所以需要重新登记
        for (auto it = views.begin(); it != views.end();) {
            bool tagFound = false;
            for(auto& registration: sceneRegistrations)
            {
                if (auto t = std::find(registration.second.begin(), registration.second.end(), it->viewType); t != registration.second.end())
                {
                    tagFound = true;
                    break;
                }
            }
            if (!tagFound)
            {
                it = views.erase(it);
            }
            else ++it;
        }
        for (int i=0;i<views.size();i++)
        {
            viewRegistrations.insert({views[i].viewType,i});
        }
    }
    
    // 获取指定场景的所有视图
    std::vector<std::shared_ptr<BaseView>> GetViewsForScene(const std::string& sceneName) {
        std::vector<std::shared_ptr<BaseView>> sceneViews;
        if (auto registration = sceneRegistrations.find(sceneName); registration != sceneRegistrations.end()) {
            for (auto& viewType : registration->second) {
                if(auto viewRegistration = viewRegistrations.find(viewType); viewRegistration != viewRegistrations.end())
                sceneViews.push_back(views[viewRegistration->second].view);
            }
        }
        return std::move(sceneViews);
    }
    
    // 获取特定类型视图
    template <std::derived_from<BaseView> T>
    std::shared_ptr<T> GetView(const std::string& sceneName) {
        auto viewRegistration = viewRegistrations.find(sceneName);
        if (viewRegistration != viewRegistrations.end()) {
            return std::dynamic_pointer_cast<T>(views[viewRegistration.second].view);
        }
        return nullptr;
    }
    
private:
    SizeF size = {0,0};
    // 私有构造函数（单例模式）
    ViewManager() :views(),viewRegistrations(),sceneRegistrations() {}
    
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

    // 场景、视图注册信息
    std::unordered_map<std::type_index, std::size_t> viewRegistrations;//记录索引，避免迭代器/指针失效。
    std::unordered_map<std::string, std::vector<std::type_index>> sceneRegistrations;
};