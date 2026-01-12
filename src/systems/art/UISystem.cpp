// UISystem.cpp
module StarSurvivor.Systems.UISystem;

import <string>;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.ExperienceComponent;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Events;
import StarSurvivor.Game.Views;

// UI系统
void UISystem::Initialize() {
    RequireComponent<PropertyComponent>();
    RequireComponent<GameStateComponent>();
    
    // 初始化ViewManager
    auto& viewManager = ViewManager::GetInstance();
    viewManager.Initialize();
    
    // 注册事件监听
    auto& eventManager = ECS::GetCoordinator().GetEventManager();
    eventManager.Subscribe<GameStartEvent>([this](ECS::EntityID entityID, std::shared_ptr<GameStartEvent> event) {
        // 处理游戏开始事件
    });
    
    eventManager.Subscribe<GamePauseEvent>([this](ECS::EntityID entityID, std::shared_ptr<GamePauseEvent> event) {
        // 处理游戏暂停事件
    });
    
    eventManager.Subscribe<GameOverEvent>([this](ECS::EntityID entityID, std::shared_ptr<GameOverEvent> event) {
        // 处理游戏结束事件
    });
    
    // 注册鼠标事件监听
    eventManager.Subscribe<MouseClickEvent>([this](ECS::EntityID entityID, std::shared_ptr<MouseClickEvent> event) {
        this->HandleMouseClick(static_cast<float>(event->x), static_cast<float>(event->y), event->button);
    });
    
    eventManager.Subscribe<MouseMoveEvent>([this](ECS::EntityID entityID, std::shared_ptr<MouseMoveEvent> event){
        this->HandleMouseMove(static_cast<float>(event->x), static_cast<float>(event->y));
    });
}

void UISystem::Update(float deltaTime) {}

void UISystem::Show(WinRTGraphicsContext *context)
{
    // 通过GameManagerSystem获取游戏状态
    auto& coordinator = ECS::GetCoordinator();
    auto gameManager = coordinator.GetSystemManager().GetSystem<GameManagerSystem>();
    auto gameState = gameManager->GetGlobalGameState();
    
    // 使用视图系统渲染
    auto& viewManager = ViewManager::GetInstance();
    viewManager.RenderAllViews(context, coordinator, gameState);
}

// 动态管理视图的方法实现
void UISystem::AddView(std::shared_ptr<BaseView> view) {
    auto& viewManager = ViewManager::GetInstance();
    viewManager.AddView(view);
}

void UISystem::RemoveView(std::shared_ptr<BaseView> view) {
    auto& viewManager = ViewManager::GetInstance();
    viewManager.RemoveView(view);
}

void UISystem::ClearAllViews() {
    auto& viewManager = ViewManager::GetInstance();
    viewManager.ClearAllViews();
}

size_t UISystem::GetViewCount() const {
    auto& viewManager = ViewManager::GetInstance();
    return viewManager.GetViewCount();
}

// 鼠标按下事件处理
void UISystem::HandleMouseClick(float x, float y, int button) {
    auto& viewManager = ViewManager::GetInstance();
    auto& views = viewManager.GetAllViews();
    
    // 遍历所有可见的视图，检查是否被点击
    for (const auto& viewInfo : views) {
        if (viewInfo.view->IsVisible()) {
            if (viewInfo.view->ContainsPoint(x, y)) {
                // 调用视图的鼠标按下处理方法
                if(viewInfo.view->OnMouseClick(x, y, button)) break;
            }
        }
    }
}

// 鼠标移动事件处理
void UISystem::HandleMouseMove(float x, float y) {
    auto& viewManager = ViewManager::GetInstance();
    auto& views = viewManager.GetAllViews();
    
    // 遍历所有可见的视图，检查鼠标是否进入或离开
    std::shared_ptr<BaseView> newMouseView = nullptr;
    for (const auto& viewInfo : views) {
        if (viewInfo.view->IsVisible()) {
            if (viewInfo.view->ContainsPoint(x, y)) {
                newMouseView = viewInfo.view;
                break; // 只处理最上层的视图
            }
        }
    }
    
    // 检查鼠标是否进入新的视图或离开当前视图
    if (newMouseView != currentMouseView) {
        if (currentMouseView) {
            // 鼠标离开当前视图
            currentMouseView->OnMouseLeave(x, y);
            auto& eventManager = ECS::GetCoordinator().GetEventManager();
            eventManager.Emit<MouseLeaveEvent>(0, static_cast<int>(x), static_cast<int>(y));
        }
        if (newMouseView) {
            // 鼠标进入新视图
            newMouseView->OnMouseEnter(x, y);
            auto& eventManager = ECS::GetCoordinator().GetEventManager();
            eventManager.Emit<MouseEnterEvent>(0, static_cast<int>(x), static_cast<int>(y));
        }
        currentMouseView = newMouseView;
    }
}

// 鼠标释放事件处理
void UISystem::HandleMouseRelease(float x, float y, int button) {
    // 暂时不需要实现
}