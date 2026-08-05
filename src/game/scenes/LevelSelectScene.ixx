// LevelSelectScene.ixx
module;


export module StarSurvivor.Game.Scenes:LevelSelectScene;
import Framework.Platform;

import Logger;
import Framework;
import GameFramework.Scene;
import GameFramework;
import StarSurvivor.Events;
import StarSurvivor.Systems.StorySystem;
import GameFramework.Components.GameStateComponent;
import StarSurvivor.Game.Views;
import GameFramework.UI.UISystem;
import StarSurvivor.Systems.GameRenderPass;
import StarSurvivor.Systems.Story.StoryManager;

// 选关场景类
export class LevelSelectScene : public Scene {
public:
    LevelSelectScene() : Scene("LevelSelectScene") {}
    
    bool Initialize() override {
        LogInfo("初始化选关场景...");
        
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
        
        // 背景由 GameRenderPass 渲染；此处只注册 UI 视图
        levelSelectView = viewManager.RegisterView<LevelSelectView>(ViewManager::ViewLayer::UI);

        levelSelectView->SetLevelSelectCallback([this](int level) 
        { SelectLevel(level);}
        );
        levelSelectView->SetBackCallback([this]() { GetGameApplication().GetSceneManager().SetActiveScene("StartScene"); });

        viewManager.Resize();
    }
    
    void RenderGame(WinRTGraphicsContext* context) override {
        GameRenderPass::GetInstance().RenderBackground(context);
    }

    void RenderUI(WinRTGraphicsContext* context) override {
        ECS::GetCoordinator().GetSystemManager().GetSystem<UISystem>()->Show(context);
    }

    void Update(float deltaTime) override {
        // 选关场景更新逻辑：需要处理事件，但不进行游戏更新
        ECS::GetCoordinator().ProcessEvents();
    }
    
    void Destroy() override {
        // 清理选关场景资源
        LogInfo("清理选关场景资源...");
        
        // 清理视图（移除本场景独占视图；Background 为跨场景共享视图）
        auto& viewManager = ViewManager::GetInstance();
        viewManager.RemoveViewByType<LevelSelectView>();
    }
    
    void OnActivated() override {
        LogInfo("选关场景被激活");
        // 场景激活时的逻辑
        // 例如：恢复视图、重新加载游戏状态等
        auto& viewManager = ViewManager::GetInstance();
        if (levelSelectView) {
            levelSelectView->SetVisible(true);
        }
        // 重新加载游戏状态
        LoadGameState();
    }
    
    void OnUnactivated() override {
        LogInfo("选关场景被取消激活");
        // 场景取消激活时的逻辑
        // 例如：隐藏视图、暂停逻辑等
        auto& viewManager = ViewManager::GetInstance();
        if (levelSelectView) {
            levelSelectView->SetVisible(false);
        }
    }
    
private:
    // 视图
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
        LogInfo("选择关卡: " + std::to_string(level));
        
        // 解锁对应的剧情
        StoryManager::GetInstance().UnlockStoryForLevel(level);
        
        // 触发游戏开始事件
        ECS::GetCoordinator().GetEventManager().Emit<GameStartEvent>(0,level-1);
    }
    
    void BackToStart() {
        LogInfo("返回开始场景...");
        // 切换到开始场景
        GetGameApplication().GetSceneManager().SetActiveScene("StartScene");
    }
    
    int unlockedLevels = 1;
    int highestCompletedLevel = 0;
};
