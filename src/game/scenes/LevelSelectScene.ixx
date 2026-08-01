// LevelSelectScene.ixx
module;

#include "depend.h"
#include "macros.h"

export module StarSurvivor.Game.Scenes:LevelSelectScene;

import Logger;
import Framework;
import Framework.Scene;
import GameFramework;
import StarSurvivor.Events;
import StarSurvivor.Systems.StorySystem;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Game.Views;
import StarSurvivor.Systems.InputSystem;
import StarSurvivor.Systems.Story.StoryManager;

// 选关场景类
export class LevelSelectScene : public Scene {
public:
    LevelSelectScene() : Scene("LevelSelectScene") {}
    
    bool Initialize() override {
        LOG_INFO("初始化选关场景...");
        
        // 加载游戏状态
        LoadGameState();
        
        // 初始化视图
        InitializeViews();
        
        // 获取输入系统
        auto& systemManager = ECS::GetCoordinator().GetSystemManager();
        inputSystem = systemManager.GetSystem<InputSystem>();
        
        // 注册输入事件回调
        if (inputSystem) {
            inputSystem->SubscribeToKeyInputEvent([this](int keyCode) {
                if(IsActive()) {HandleKeyInput(keyCode); return false;}
                return true;
            });
        }
        
        return true;
    }
    
    void InitializeViews() {
        auto& viewManager = ViewManager::GetInstance();
        viewManager.Initialize();
        
        // 使用新的注册方法为场景注册视图
        backgroundView = viewManager.RegisterViewForScene<BackgroundView>(GetName(), ViewManager::ViewLayer::Background);
        levelSelectView = viewManager.RegisterViewForScene<LevelSelectView>(GetName(), ViewManager::ViewLayer::UI);

        levelSelectView->SetLevelSelectCallback([this](int level) 
        { SelectLevel(level);}
        );
        levelSelectView->SetBackCallback([this]() { GetGameFramework().GetSceneManager().SetActiveScene("StartScene"); });

        viewManager.Resize();
    }
    
    void Update(float deltaTime) override {
        // 选关场景更新逻辑：需要处理事件，但不进行游戏更新
        ECS::GetCoordinator().ProcessEvents();
    }
    
    void Destroy() override {
        // 清理选关场景资源
        LOG_INFO("清理选关场景资源...");
        
        // 清理视图（只注销当前场景的视图）
        auto& viewManager = ViewManager::GetInstance();
        viewManager.UnregisterViewsForScene(GetName());
    }
    
    void OnActivated() override {
        LOG_INFO("选关场景被激活");
        // 场景激活时的逻辑
        // 例如：恢复视图、重新加载游戏状态等
        auto& viewManager = ViewManager::GetInstance();
        if (backgroundView) {
            backgroundView->SetVisible(true);
        }
        if (levelSelectView) {
            levelSelectView->SetVisible(true);
        }
        // 重新加载游戏状态
        LoadGameState();
    }
    
    void OnUnactivated() override {
        LOG_INFO("选关场景被取消激活");
        // 场景取消激活时的逻辑
        // 例如：隐藏视图、暂停逻辑等
        auto& viewManager = ViewManager::GetInstance();
        if (backgroundView) {
            backgroundView->SetVisible(false);
        }
        if (levelSelectView) {
            levelSelectView->SetVisible(false);
        }
    }
    
private:
    // 视图
    std::shared_ptr<BackgroundView> backgroundView;
    std::shared_ptr<LevelSelectView> levelSelectView;
    
    // 输入系统
    std::shared_ptr<InputSystem> inputSystem = nullptr;
    
    void LoadGameState() {
        // 加载游戏状态，获取已解锁的关卡和剧情
        // 这里可以从文件或内存中加载
        unlockedLevels = 3; // 默认解锁前3关
        highestCompletedLevel = 1; // 最高完成关卡
    }
    
    void HandleKeyInput(int keyCode) {
        // 处理按键事件
        if (keyCode >= '1' && keyCode <= '9') {
            // 选择关卡
            int level = keyCode - '0';
            if (level <= unlockedLevels) {
                SelectLevel(level);
            }
        } else if (keyCode == VK_ESCAPE) {
            // 返回开始场景
            BackToStart();
        }
    }
    
    void SelectLevel(int level) {
        LOG_INFO("选择关卡: " + std::to_string(level));
        
        // 解锁对应的剧情
        StoryManager::GetInstance().UnlockStoryForLevel(level);
        
        // 触发游戏开始事件
        ECS::GetCoordinator().GetEventManager().Emit<GameStartEvent>(0,level-1);
    }
    
    void BackToStart() {
        LOG_INFO("返回开始场景...");
        // 切换到开始场景
        GetGameFramework().GetSceneManager().SetActiveScene("StartScene");
    }
    
    int unlockedLevels = 1;
    int highestCompletedLevel = 0;
};
