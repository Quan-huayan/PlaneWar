// StartScene.ixx
module;


export module StarSurvivor.Game.Scenes:StartScene;
import Framework.Platform;

import Logger;
import Framework;
import GameFramework.Scene;
import GameFramework;
import StarSurvivor.Events;
import StarSurvivor.Game.Views;
import GameFramework.UI.UISystem;
import StarSurvivor.Systems.GameRenderPass;

// 开始场景类
export class StartScene : public Scene {
public:
    StartScene() : Scene("StartScene") {}
    
    bool Initialize() override {
        LogInfo("初始化开始场景...");
        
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
        
        // 背景由 GameRenderPass 渲染；此处只注册 UI 视图
        gameStartView = viewManager.RegisterView<GameStartView>(ViewManager::ViewLayer::UI);
        helpView = viewManager.RegisterView<HelpView>(ViewManager::ViewLayer::Popup);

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
    
    void RenderGame(WinRTGraphicsContext* context) override {
        GameRenderPass::GetInstance().RenderBackground(context);
    }

    void RenderUI(WinRTGraphicsContext* context) override {
        ECS::GetCoordinator().GetSystemManager().GetSystem<UISystem>()->Show(context);
    }

    void Update(float deltaTime) override {
        // 开始场景更新逻辑：需要处理事件，但不进行游戏更新
        ECS::GetCoordinator().ProcessEvents();
    }
    
    void Destroy() override {
        // 清理开始场景资源
        LogInfo("清理开始场景资源...");
        
        // 清理视图（移除本场景独占视图；Background 为跨场景共享视图）
        auto& viewManager = ViewManager::GetInstance();
        viewManager.RemoveViewByType<GameStartView>();
        viewManager.RemoveViewByType<HelpView>();
    }
    
    void OnActivated() override {
        LogInfo("开始场景被激活");
        // 场景激活时的逻辑
        // 例如：恢复视图、重新注册事件监听等
        auto& viewManager = ViewManager::GetInstance();
        if (gameStartView) {
            gameStartView->SetVisible(true);
        }
        if (helpView) {
            helpView->SetVisible(false);
        }
    }
    
    void OnUnactivated() override {
        LogInfo("开始场景被取消激活");
        // 场景取消激活时的逻辑
        // 例如：隐藏视图、暂停逻辑等
        auto& viewManager = ViewManager::GetInstance();
        if (gameStartView) {
            gameStartView->SetVisible(false);
        }
        if (helpView) {
            helpView->SetVisible(false);
        }
    }
    
private:
    // 视图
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
        LogInfo("开始游戏...");
        // 触发游戏开始事件
        ECS::GetCoordinator().GetEventManager().Emit<GameStartEvent>(0);
    }
    
    void EnterLevelSelect() {
        LogInfo("进入选关界面...");
        // 切换到选关场景
        GetGameApplication().GetSceneManager().SetActiveScene("LevelSelectScene");
    }
    
    void ExitGame() {
        LogInfo("退出游戏...");
        // 退出游戏逻辑
        PostQuitMessage(0);
    }
};
