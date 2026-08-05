// StarSurvivorGame.h
module;

export module StarSurvivor.Game;

// 注意它只负责游戏流程和系统协调

import std;

import Logger;
import Framework;
import GameFramework;
import StarSurvivor.Events;
import StarSurvivor.Game.Scenes;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.ExperienceComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.MissileComponent;
import StarSurvivor.Components.AudioComponent;
import StarSurvivor.Systems.PhysicsSystem;
import StarSurvivor.Systems.AnimationSystem;
import StarSurvivor.Systems.EntityExpiredSystem;
import StarSurvivor.Systems.WeaponSystem;
import StarSurvivor.Systems.ScriptSystem;
import StarSurvivor.Systems.CameraSystem;
import StarSurvivor.Systems.RenderSystem;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Systems.UpgradeSystem;
import StarSurvivor.Systems.EnemySpawnSystem;
import StarSurvivor.Systems.CollisionRules;
import GameFramework.UI.UISystem;
import StarSurvivor.UIStateCollector;
import StarSurvivor.Systems.PickupSystem;
import StarSurvivor.Systems.EffectSystem;
import StarSurvivor.Systems.AudioSystem;
import StarSurvivor.AssetIds;
import StarSurvivor.Game.Config;
import StarSurvivor.Game.ConfigLoader;
import Framework.ResourceManifest;
import StarSurvivor.Game.Views;
import StarSurvivor.Game.UIEvents;

// 编译时收集的系统类型列表（核心注册顺序即更新顺序）
using CoreSystemTypes = ECS::SystemTypeList<
    InputSystem, PhysicsSystem, AnimationSystem, EntityExpiredSystem,
    WeaponSystem, ScriptSystem, CameraSystem, RenderSystem,
    GameManagerSystem, AudioSystem>;

// 脚本启动后初始化的核心系统（Render/Animation/Physics 需先就绪）
using PostScriptCoreTypes = ECS::SystemTypeList<
    EntityExpiredSystem, GameManagerSystem, AudioSystem,
    InputSystem, WeaponSystem, CameraSystem>;

// 游戏系统（注册顺序即更新顺序）
using GameSystemTypes = ECS::SystemTypeList<
    UpgradeSystem, EnemySpawnSystem, CollisionSystem, CollisionRules,
    UISystem, PickupSystem, EffectSystem>;

export class StarSurvivorGame : public Game {
public:
    bool Initialize() override {
        // 注册游戏开始事件监听
        auto& eventManager = ECS::GetCoordinator().GetEventManager();
        eventManager.Subscribe<GameStartEvent>([this](ECS::EntityID entity, std::shared_ptr<GameStartEvent> event) {
            HandleGameStart(event->level);
        });
        // 场景切换事件（具体层发起，如 GameEndView 进入剧情场景）
        eventManager.Subscribe<SceneChangeEvent>([this](ECS::EntityID, std::shared_ptr<SceneChangeEvent> event) {
            GetGameApplication().GetSceneManager().SetActiveScene(event->sceneName);
        });

        auto& coordinator = ECS::GetCoordinator();
        // 注册通用组件
        coordinator.RegisterComponent<TransformComponent>();
        coordinator.RegisterComponent<SpriteComponent>();
        coordinator.RegisterComponent<AnimationComponent>();
        coordinator.RegisterComponent<PhysicsComponent>();
        coordinator.RegisterComponent<CollisionComponent>();
        coordinator.RegisterComponent<CameraComponent>();
        coordinator.RegisterComponent<NodeComponent>();
        // 注册游戏组件
        coordinator.RegisterComponent<PropertyComponent>();
        coordinator.RegisterComponent<WeaponComponent>();
        coordinator.RegisterComponent<BulletComponent>();
        coordinator.RegisterComponent<MissileComponent>();
        coordinator.RegisterComponent<EnemyComponent>();
        coordinator.RegisterComponent<GameStateComponent>();
        coordinator.RegisterComponent<ExperienceComponent>();
        coordinator.RegisterComponent<PlayerShipComponent>();

        // 编译时收集注册核心系统（注册顺序即更新顺序）
        LogInfo("注册核心系统");
        coordinator.RegisterSystems(CoreSystemTypes{});
        LogInfo("注册游戏系统");
        coordinator.RegisterSystems(GameSystemTypes{});
        LogInfo("系统注册完成");
        // 绑定成员指针（折叠注册不赋值，外部引用经成员访问）
        inputSystem = coordinator.GetSystem<InputSystem>();
        physicsSystem = coordinator.GetSystem<PhysicsSystem>();
        animationSystem = coordinator.GetSystem<AnimationSystem>();
        entityExpiredSystem = coordinator.GetSystem<EntityExpiredSystem>();
        weaponSystem = coordinator.GetSystem<WeaponSystem>();
        scriptSystem = coordinator.GetSystem<ScriptSystem>();
        cameraSystem = coordinator.GetSystem<CameraSystem>();
        renderSystem = coordinator.GetSystem<RenderSystem>();
        gameManagerSystem = coordinator.GetSystem<GameManagerSystem>();
        audioSystem = coordinator.GetSystem<AudioSystem>();
        upgradeSystem = coordinator.GetSystem<UpgradeSystem>();
        enemySpawnSystem = coordinator.GetSystem<EnemySpawnSystem>();
        collisionSystem = coordinator.GetSystem<CollisionSystem>();
        collisionRules = coordinator.GetSystem<CollisionRules>();
        uiSystem = coordinator.GetSystem<UISystem>();
        pickupSystem = coordinator.GetSystem<PickupSystem>();
        effectSystem = coordinator.GetSystem<EffectSystem>();

        // 初始化核心系统（渲染/动画/物理在脚本启动前；其余按列表顺序折叠）
        renderSystem->Initialize();
        animationSystem->Initialize();
        physicsSystem->Initialize();
        scriptSystem->Initialize();
        scriptSystem->Start();
        LogInfo("核心系统初始化开始");
        coordinator.InitializeSystems(PostScriptCoreTypes{});
        LogInfo("核心系统初始化完成");
        coordinator.InitializeSystems(GameSystemTypes{});
        LogInfo("系统初始化完成");

        // 注入 HUD 快照收集器（UISystem 为通用框架系统，收集逻辑保留在游戏层）
        uiSystem->SetHUDStateCollector([]() { return UIStateCollector::Collect(); });

        // UI 事件 → 游戏事件桥接（UISystem 中间层；视图只发 UI 事件，不直接操作游戏事件系统）
        uiSystem->BridgeUIEventToGame<ResumeClickedEvent>([]() {
            ECS::GetCoordinator().GetEventManager().Emit<GamePauseEvent>(ECS::INVALID_ENTITY_ID, false);
        });
        uiSystem->BridgeUIEventToGame<RestartClickedEvent>([]() {
            ECS::GetCoordinator().GetEventManager().Emit<GameResetEvent>(ECS::INVALID_ENTITY_ID);
        });
        uiSystem->BridgeUIEventToGame<MainMenuClickedEvent>([]() {
            ECS::GetCoordinator().GetEventManager().Emit<ReturnToMainMenuEvent>(ECS::INVALID_ENTITY_ID);
        });
        uiSystem->BridgeUIEventToGame<StoryClickedEvent>([]() {
            ECS::GetCoordinator().GetEventManager().Emit<SceneChangeEvent>(ECS::INVALID_ENTITY_ID, "StoryScene");
        });

        // 所有系统 RequireComponent 就绪后，重估现有实体的系统匹配
        coordinator.RefreshSystemMatches();
        LogInfo("系统匹配刷新完成");

        // 集中加载配置（manifest / 语言包 / 场景内容；统一路径回退与 C API 读取）
        ConfigLoader::LoadAll();
        LogInfo("配置加载完成");

        // 应用配置的默认文本字体（缺省与框架一致，零视觉变化）
        const auto& cfg = ConfigManager::GetInstance().GetConfig();
        SetDefaultTextFont(cfg.fontFamily, cfg.fontLocale);

        // 初始化背景音乐（经 AudioSystem 统一播放）
        audioSystem->PlayMusicByAsset(AssetMusicBackground);
        audioSystem->SetMusicVolume(0.3f);

        // 创建场景
        CreateScenes();

        return true;
    }

    void HandleGameStart(int level) {
        LogInfo("游戏开始...");
        // 切换到游戏场景（ResetGame 排队重置事件，场景激活后重建实体；
        // 难度经 GameManagerSystem 的 GameStartEvent→resetDifficulty 链传递，场景重建时应用）
        ECS::GetCoordinator().GetSystemManager().GetSystem<GameManagerSystem>()->ResetGame();
        GetGameApplication().GetSceneManager().SetActiveScene("GameScene");
    }

    // 输入转发：窗口输入经 GameApplication 转交到这里
    void OnKeyDown(int keyCode) override { if (inputSystem) inputSystem->OnKeyDown(keyCode); }
    void OnKeyUp(int keyCode) override { if (inputSystem) inputSystem->OnKeyUp(keyCode); }
    void OnMouseMove(int x, int y) override { if (inputSystem) inputSystem->OnMouseMove(x, y); }
    void OnMouseDown(int x, int y, int button) override { if (inputSystem) inputSystem->OnMouseDown(x, y, button); }
    void OnMouseUp(int x, int y, int button) override { if (inputSystem) inputSystem->OnMouseUp(x, y, button); }

    // 窗口缩放：通知视图层
    void OnResize(int width, int height) override {
        ViewManager::GetInstance().Resize(width, height);
    }

private:
    void CreateScenes() {
        auto& sceneManager = GetGameApplication().GetSceneManager();

        // 创建开始场景
        auto startScene = sceneManager.CreateScene<StartScene>("StartScene");
        if (startScene) {
            LogInfo("创建开始场景成功");
        }

        // 创建选关场景
        auto levelSelectScene = sceneManager.CreateScene<LevelSelectScene>("LevelSelectScene");
        if (levelSelectScene) {
            LogInfo("创建选关场景成功");
        }

        // 创建游戏场景
        auto gameScene = sceneManager.CreateScene<GameScene>("GameScene");
        if (gameScene) {
            LogInfo("创建游戏场景成功");
        }

        // 创建剧情场景
        auto storyScene = sceneManager.CreateScene<StoryScene>("StoryScene");
        if (storyScene) {
            LogInfo("创建剧情场景成功");
        }

        // 设置开始场景为默认场景
        sceneManager.SetActiveScene("StartScene");
        LogInfo("默认场景设置为开始场景");
    }

private:
    // 核心系统
    std::shared_ptr<InputSystem> inputSystem;
    std::shared_ptr<PhysicsSystem> physicsSystem;
    std::shared_ptr<AnimationSystem> animationSystem;
    std::shared_ptr<EntityExpiredSystem> entityExpiredSystem;
    std::shared_ptr<WeaponSystem> weaponSystem;
    std::shared_ptr<ScriptSystem> scriptSystem;
    std::shared_ptr<CameraSystem> cameraSystem;
    std::shared_ptr<RenderSystem> renderSystem;
    std::shared_ptr<GameManagerSystem> gameManagerSystem;
    std::shared_ptr<AudioSystem> audioSystem;

    // 游戏系统
    std::shared_ptr<UpgradeSystem> upgradeSystem;
    std::shared_ptr<EnemySpawnSystem> enemySpawnSystem;
    std::shared_ptr<CollisionSystem> collisionSystem;
    std::shared_ptr<CollisionRules> collisionRules;
    std::shared_ptr<UISystem> uiSystem;
    std::shared_ptr<PickupSystem> pickupSystem;
    std::shared_ptr<EffectSystem> effectSystem;


};
