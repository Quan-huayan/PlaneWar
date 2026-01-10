// ViewManager.ixx
export module StarSurvivor.Game.Views:ViewManager;

import <vector>;
import <memory>;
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
    
    // 动画类型枚举
    enum class AnimationType {
        FadeIn,            // 淡入
        FadeOut,           // 淡出
        SlideInFromLeft,   // 从左侧滑入
        SlideInFromRight,  // 从右侧滑入
        SlideInFromTop,    // 从顶部滑入
        SlideInFromBottom, // 从底部滑入
        SlideOutToLeft,    // 滑出到左侧
        SlideOutToRight,   // 滑出到右侧
        SlideOutToTop,     // 滑出到顶部
        SlideOutToBottom   // 滑出到底部
    };
    
    // 视图信息结构体，包含视图指针和层级信息
    struct ViewInfo {
        std::shared_ptr<BaseView> view;
        ViewLayer layer;
        float animationProgress;  // 动画进度 (0.0f - 1.0f)
        AnimationType currentAnimation;  // 当前动画类型
        bool isAnimating;  // 是否正在动画中
        
        ViewInfo(std::shared_ptr<BaseView> v, ViewLayer l) 
            : view(v), layer(l), animationProgress(0.0f), 
              currentAnimation(AnimationType::FadeIn), isAnimating(false) {}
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
    
    // 更新视图动画
    void UpdateAnimations(float deltaTime) {
        for (auto& viewInfo : views) {
            if (viewInfo.isAnimating) {
                // 更新动画进度
                viewInfo.animationProgress += deltaTime * 2.0f; // 动画速度
                if (viewInfo.animationProgress > 1.0f) {
                    viewInfo.animationProgress = 1.0f;
                    viewInfo.isAnimating = false;
                }
                
                // 应用动画效果
                ApplyAnimation(viewInfo);
            }
        }
    }
    
    // 添加自定义视图
    void AddView(std::shared_ptr<BaseView> view) {
        AddView(view, ViewLayer::UI); // 默认层级为UI层
    }
    
    // 添加自定义视图（指定层级）
    void AddView(std::shared_ptr<BaseView> view, ViewLayer layer) {
        views.emplace_back(view, layer);
        view->Initialize();
        view->SetVisible(false);//默认不可见
    }
    
    // 添加自定义视图（指定层级和动画）
    void AddView(std::shared_ptr<BaseView> view, ViewLayer layer, AnimationType animation) {
        views.emplace_back(view, layer);
        view->Initialize();
        AnimateView(view, animation);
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
    
    // 移除视图（带动画）
    void RemoveViewWithAnimation(std::shared_ptr<BaseView> view, AnimationType animation) {
        for (auto& viewInfo : views) {
            if (viewInfo.view == view) {
                viewInfo.currentAnimation = animation;
                viewInfo.animationProgress = 0.0f;
                viewInfo.isAnimating = true;
                // 动画结束后移除视图
                // 实际实现中可能需要在UpdateAnimations中检查并移除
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
    
    // 为视图添加动画效果
    void AnimateView(std::shared_ptr<BaseView> view, AnimationType animation) {
        for (auto& viewInfo : views) {
            if (viewInfo.view == view) {
                viewInfo.currentAnimation = animation;
                viewInfo.animationProgress = 0.0f;
                viewInfo.isAnimating = true;
                break;
            }
        }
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
    
    // 应用动画效果
    void ApplyAnimation(ViewInfo& viewInfo) {
        // 这里可以根据动画类型和进度应用相应的变换
        // 实际实现需要根据项目的渲染系统来调整
        // 例如：修改视图的位置、透明度等属性
        float progress = viewInfo.animationProgress;
        
        switch (viewInfo.currentAnimation) {
        case AnimationType::FadeIn:
            // 淡入效果：透明度从0到1
            // viewInfo.view->SetOpacity(progress);
            break;
        case AnimationType::FadeOut:
            // 淡出效果：透明度从1到0
            // viewInfo.view->SetOpacity(1.0f - progress);
            break;
        case AnimationType::SlideInFromLeft:
            // 从左侧滑入效果：X坐标从-宽度到0
            // float width = viewInfo.view->GetWidth();
            // viewInfo.view->SetPosition({-width * (1.0f - progress), viewInfo.view->GetPosition().y});
            break;
        // 其他动画类型的实现...
        default:
            break;
        }
    }
    
    // 视图列表
    std::vector<ViewInfo> views;
};