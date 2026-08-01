// StartScene.ixx
module;

#include "depend.h"
#include "macros.h"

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
        
        // 使用新的注册方法为场景注册视图
        backgroundView = viewManager.RegisterViewForScene<BackgroundView>(GetName(), ViewManager::ViewLayer::Background);
        gameStartView = viewManager.RegisterViewForScene<GameStartView>(GetName(), ViewManager::ViewLayer::UI);
        helpView = viewManager.RegisterViewForScene<HelpView>(GetName(), ViewManager::ViewLayer::Popup);

        // 注册回调
        gameStartView->SetStartGameCallback([this](){this->StartGame();});
        gameStartView->SetLevelSelectCallback([this](){this->EnterLevelSelect();});
        gameStartView->SetExitGameCallback([this](){this->ExitGame();});
        gameStartView->SetHelpCallback([this](){
            if(!helpView->IsVisible()) helpView->SetVisible(true);
            else helpView->SetVisible(false);
        });

        viewManager.Resize();
    }
    
    void Update(float deltaTime) override {
        // 开始场景更新逻辑：需要处理事件，但不进行游戏更新
        ECS::GetCoordinator().ProcessEvents();
    }
    
    void Destroy() override {
        // 清理开始场景资源
        LOG_INFO("清理开始场景资源...");
        
        // 清理视图（只注销当前场景的视图）
        auto& viewManager = ViewManager::GetInstance();
        viewManager.UnregisterViewsForScene(GetName());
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
        if (helpView) {
            helpView->SetVisible(false);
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
        if (helpView) {
            helpView->SetVisible(false);
        }
    }
    
private:
    // 视图
    std::shared_ptr<BackgroundView> backgroundView;
    std::shared_ptr<GameStartView> gameStartView;
    std::shared_ptr<HelpView> helpView;
    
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
        PostQuitMessage(0);
    }
};
