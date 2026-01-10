// StartScene.ixx
module;

#include "../../pch.h"

export module StarSurvivor.Game.Scenes:StartScene;

import Logger;
import Framework;
import Framework.Scene;
import GameFramework;
import StarSurvivor.Events;
import StarSurvivor.Game.Views;
import StarSurvivor.Systems.InputSystem;

// 开始场景类
export class StartScene : public Scene {
public:
    StartScene() : Scene("StartScene") {}
    
    bool Initialize() override {
        LOG_INFO("初始化开始场景...");
        
        // 初始化视图
        InitializeViews();
        
        // 获取输入系统
        auto& systemManager = ECS::GetCoordinator().GetSystemManager();
        inputSystem = systemManager.GetSystem<InputSystem>();
        
        // 注册输入事件回调
        if (inputSystem) {
            inputSystem->SubscribeToKeyInputEvent([this](int keyCode) -> bool {
                if(IsActive()) {HandleKeyInput(keyCode); return false;}
                return true;
            });
        }
        
        return true;
    }
    
    void InitializeViews() {
        auto& viewManager = ViewManager::GetInstance();
        viewManager.Initialize();
        
        // 创建并初始化背景视图
        backgroundView = std::make_shared<BackgroundView>();
        backgroundView->Initialize();
        backgroundView->SetVisible(true);
        
        // 创建并初始化游戏开始视图
        gameStartView = std::make_shared<GameStartView>();
        gameStartView->Initialize();
        gameStartView->SetVisible(true);
        
        // 添加到视图管理器
        viewManager.AddView(std::static_pointer_cast<BaseView>(backgroundView), ViewManager::ViewLayer::Background);
        viewManager.AddView(std::static_pointer_cast<BaseView>(gameStartView), ViewManager::ViewLayer::UI);
    }
    
    void Update(float deltaTime) override {
        // 开始场景更新逻辑：需要处理事件，但不进行游戏更新
        ECS::GetCoordinator().ProcessEvents();
    }
    
    void Destroy() override {
        // 清理开始场景资源
        LOG_INFO("清理开始场景资源...");
        
        // 清理视图
        auto& viewManager = ViewManager::GetInstance();
        viewManager.ClearAllViews();
    }
    
    void OnActivated() override {
        LOG_INFO("开始场景被激活");
        // 场景激活时的逻辑
        // 例如：恢复视图、重新注册事件监听等
        auto& viewManager = ViewManager::GetInstance();
        if (backgroundView) {
            backgroundView->SetVisible(true);
        }
        if (gameStartView) {
            gameStartView->SetVisible(true);
        }
    }
    
    void OnUnactivated() override {
        LOG_INFO("开始场景被取消激活");
        // 场景取消激活时的逻辑
        // 例如：隐藏视图、暂停逻辑等
        auto& viewManager = ViewManager::GetInstance();
        if (backgroundView) {
            backgroundView->SetVisible(false);
        }
        if (gameStartView) {
            gameStartView->SetVisible(false);
        }
    }
    
private:
    // 视图
    std::shared_ptr<BaseView> backgroundView;
    std::shared_ptr<BaseView> gameStartView;
    
    // 输入系统
    std::shared_ptr<InputSystem> inputSystem = nullptr;
    
    void HandleKeyInput(int keyCode) {
        // 处理按键事件
        if (keyCode == '1') {
            // 开始游戏
            StartGame();
        } else if (keyCode == '2') {
            // 进入选关界面
            EnterLevelSelect();
        } else if (keyCode == '3') {
            // 退出游戏
            ExitGame();
        }
    }
    
    void StartGame() {
        LOG_INFO("开始游戏...");
        // 触发游戏开始事件
        ECS::GetCoordinator().GetEventManager().Emit<GameStartEvent>(0);
    }
    
    void EnterLevelSelect() {
        LOG_INFO("进入选关界面...");
        // 切换到选关场景
        GetGameFramework().GetSceneManager().SetActiveScene("LevelSelectScene");
    }
    
    void ExitGame() {
        LOG_INFO("退出游戏...");
        // 退出游戏逻辑
    }
};
