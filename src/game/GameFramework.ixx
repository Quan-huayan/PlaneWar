module;

#include "depend.h"
#include "macros.h"

export module GameFramework;

import std;

import Logger;
import Utils;
import Framework;
import Framework.GameObject;
import Framework.Scene;
import Framework.ResourceManager;
import StarSurvivor.Game.Config;
import StarSurvivor.Systems.RenderSystem;
import StarSurvivor.Systems.InputSystem;
import StarSurvivor.Systems.ScriptSystem;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Systems.PhysicsSystem;
import StarSurvivor.Systems.AnimationSystem;
import StarSurvivor.Systems.EntityExpiredSystem;
import StarSurvivor.Systems.WeaponSystem;
import StarSurvivor.Systems.CameraSystem;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Components.ScriptComponent;
import StarSurvivor.Components.CollisionComponent;
import StarSurvivor.Components.PhysicsComponent;
import StarSurvivor.Components.AnimationComponent;
import StarSurvivor.Components.NodeComponent;
import StarSurvivor.Components.CameraComponent;
import StarSurvivor.Game.Views;
import StarSurvivor.Systems.Tools.EntityFactory;

// 游戏主类的抽象类
export class Game {
public:
    virtual ~Game() = default;
    virtual bool Initialize() = 0;
    virtual void RenderPrepare(WinRTGraphicsContext* context) = 0;
    void ReceiveGameEntity(std::unique_ptr<ECS::Entity> _gameEntity)
    {
        gameEntity = std::move(_gameEntity);
    };
protected:
    std::unique_ptr<ECS::Entity> gameEntity;
};

// 游戏框架主类
export class GameFramework {
public:
    static GameFramework& GetInstance() {
        static GameFramework instance;
        return instance;
    }
    
    bool Initialize(GraphicsWindow& win, int width, int height, std::shared_ptr<Game> gameInstance) {
        window = &win;
        
        // 初始化配置管理器
        configManager = std::make_unique<ConfigManager>("config");
        
        // 初始化资源管理器
        ResourceManager::GetInstance().Initialize(window->GetGraphicsContext());
        ResourceLoader::GetInstance().Initialize(window->GetGraphicsContext());
        Resources::PreloadCommon();
        
        // 预加载敌人资源
        EntityFactory::PreloadEnemyResources();
        
        // 初始化ECS
        ECS::GetCoordinator().Initialize();

        // 注册所有组件类型
        auto& coordinator = ECS::GetCoordinator();
        coordinator.RegisterComponent<TransformComponent>();
        coordinator.RegisterComponent<SpriteComponent>();
        coordinator.RegisterComponent<AnimationComponent>();
        coordinator.RegisterComponent<PhysicsComponent>();
        coordinator.RegisterComponent<CollisionComponent>();
        coordinator.RegisterComponent<CameraComponent>();
        coordinator.RegisterComponent<NodeComponent>();

        // 注册顺序也是更新顺序
        inputSystem = coordinator.RegisterSystem<InputSystem>();
        physicsSystem = coordinator.RegisterSystem<PhysicsSystem>();
        animationSystem = coordinator.RegisterSystem<AnimationSystem>();
        entityExpiredSystem = coordinator.RegisterSystem<EntityExpiredSystem>();
        weaponSystem = coordinator.RegisterSystem<WeaponSystem>();
        scriptSystem = coordinator.RegisterSystem<ScriptSystem>();
        cameraSystem = coordinator.RegisterSystem<CameraSystem>();
        renderSystem = coordinator.RegisterSystem<RenderSystem>();
        gameManagerSystem = coordinator.RegisterSystem<GameManagerSystem>();
        
        // 初始化场景管理器
        sceneManager = std::make_unique<SceneManager>();
        
        // 初始化图形上下文在游戏框架之前完成
        //if (!graphicsContext.Initialize(hwnd)) { return false; }
        
        window->GetGraphicsContext()->Resize(width, height);      

        // 渲染,动画与物理系统初始化
        renderSystem->Initialize();
        animationSystem->Initialize();
        physicsSystem->Initialize();
        
        // 启动脚本系统
        scriptSystem->Initialize();
        scriptSystem->Start();

        // 实体清除系统初始化
        entityExpiredSystem->Initialize();
        
        // 初始化游戏管理器
        gameManagerSystem->Initialize();
        
        // 初始化计时器
        lastTime = std::chrono::high_resolution_clock::now();
        window->SetTimer(10, &TimerProc); // 约60 FPS //这里必须是16ms，否则会出现果冻问题：V-SYNC.
        
        isInitialized = true;

        // 输入系统初始化
        inputSystem->Initialize();

        // 武器刷新系统初始化
        weaponSystem->Initialize();
        
        // 相机系统初始化
        cameraSystem->Initialize();

        // 创建游戏实例
        game = gameInstance;
        game->ReceiveGameEntity(ECS::GetCoordinator().GetGameEntity()); //取走gameEntity

        return game->Initialize();
    }

    void RenderPrepare()
    {
        game->RenderPrepare(GetInstance().window->GetGraphicsContext());
    }
    
    void Update() {
        if (!isInitialized) return;

        // 计算增量时间
        auto currentTime = std::chrono::high_resolution_clock::now();
        auto deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
        lastTime = currentTime;
        
        // 限制最大deltaTime
        if (deltaTime > 0.1f) {
            deltaTime = 0.1f;
        }
        
        // 更新场景
        sceneManager->Update(deltaTime);

        // 发送一个 PAINT 消息以触发渲染
        window->Invalidate();
    }

    void Render()
    {
        window->SetTimer(10, &TimerProc); //重新出发计时器确保不漏帧。
        sceneManager->Render(GetInstance().window->GetGraphicsContext());
    }
    
    void Resize(int width, int height) {
        window->GetGraphicsContext()->Resize(width, height);
        // 通知所有视图窗口大小变化
        ViewManager::GetInstance().Resize(width, height);
    }
    
    void Shutdown() {
        if (!isInitialized) return;
        
        // 关闭脚本系统
        scriptSystem->Shutdown();
        
        // 清空场景
        if (auto currentScene = GetCurrentScene()) {
            currentScene->Clear();
        }
        
        isInitialized = false;
    }
    
    // 输入处理
    void OnKeyDown(int keyCode) {
        inputSystem->SetKeyState(keyCode, true);
    }
    
    void OnKeyUp(int keyCode) {
        inputSystem->SetKeyState(keyCode, false);
    }
    
    void OnMouseMove(int x, int y) {
        inputSystem->SetMousePosition(static_cast<float>(x), static_cast<float>(y));
    }
    
    void OnMouseDown(int x, int y, int button) {
        inputSystem->SetMousePosition(static_cast<float>(x), static_cast<float>(y));
        inputSystem->SetMouseButton(button, true);
    }
    
    void OnMouseUp(int x, int y, int button) {
        inputSystem->SetMousePosition(static_cast<float>(x), static_cast<float>(y));
        inputSystem->SetMouseButton(button, false);
    }
    
    void LoadScene(const std::string& name) {
        sceneManager->SetActiveScene(name);
    }
    
    Scene* GetCurrentScene() {
        return sceneManager->GetActiveScene();
    }
    
    // 游戏对象管理
    GameObject CreateGameObject(const std::string& name = "GameObject") {
        if (auto currentScene = GetCurrentScene()) {
            return currentScene->CreateGameObject(name);
        }
        return GameObject();
    }
    
    GameObject CreateSprite(const std::string& name, const ColorF& color, float width, float height) {
        if (auto currentScene = GetCurrentScene()) {
            return currentScene->CreateSprite(name, color, width, height);
        }
        return GameObject();
    }
    
    // 调试功能
    void SetDebugMode(bool debug) {
        if (auto currentScene = GetCurrentScene()) {
            currentScene->SetDebugMode(debug);
        }
    }
    
    // 获取系统
    InputSystem* GetInputSystem() { return inputSystem.get(); }
    GameManagerSystem* GetGameManagerSystem() { return gameManagerSystem.get(); }
    
    // 获取配置管理器
    ConfigManager& GetConfigManager() { return *configManager; }
    
    // 获取场景管理器
    SceneManager& GetSceneManager() { return *sceneManager; }
    
    // 窗口管理
    void SetWindowPosition(int x, int y) {
        if (window) {
            window->SetPosition(x, y);
        }
    }

public:
    // 游戏循环
    static VOID CALLBACK TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime) {
        GetInstance().Update();
    }
    
private:
    GameFramework() = default;
    
    GraphicsWindow* window = nullptr;
    
    // 系统指针
    std::shared_ptr<RenderSystem> renderSystem;
    std::shared_ptr<PhysicsSystem> physicsSystem;
    std::shared_ptr<AnimationSystem> animationSystem;
    std::shared_ptr<InputSystem> inputSystem;
    std::shared_ptr<GameManagerSystem> gameManagerSystem;
    std::shared_ptr<ScriptSystem> scriptSystem;
    std::shared_ptr<EntityExpiredSystem> entityExpiredSystem;
    std::shared_ptr<WeaponSystem> weaponSystem;
    std::shared_ptr<CameraSystem> cameraSystem;
    
    // 配置管理器
    std::unique_ptr<ConfigManager> configManager;
    std::unique_ptr<SceneManager> sceneManager;
    
    std::chrono::high_resolution_clock::time_point lastTime;
    bool isInitialized = false;

    std::shared_ptr<Game> game = nullptr;// 游戏实例，它应该负责游戏流程和场景切换
};

// 全局访问器
export inline GameFramework& GetGameFramework() {
    return GameFramework::GetInstance();
}