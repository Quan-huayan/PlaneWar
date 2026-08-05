// GameScene.ixx
module;


export module StarSurvivor.Game.Scenes:GameScene;
import Framework.Platform;
import StarSurvivor.AssetIds;

import Logger;
import Framework;
import GameFramework.Scene;
import GameFramework.GameObject;
import GameFramework;
import StarSurvivor.Systems.Tools.PrefabFactory;
import GameFramework.Screen;
import StarSurvivor.Events;
import GameFramework.Components.GameStateComponent;
import GameFramework.Components.TransformComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.WeaponComponent;
import GameFramework.Components.PhysicsComponent;
import StarSurvivor.Components.ExperienceComponent;
import StarSurvivor.Components.BulletComponent;
import GameFramework.Components.CollisionComponent;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Systems.StorySystem;
import GameFramework.UI.UISystem;
import StarSurvivor.Systems.UpgradeSystem;
import StarSurvivor.Systems.UpgradeTypes;
import StarSurvivor.Systems.RenderSystem;
import StarSurvivor.Systems.Story.StoryManager;
import StarSurvivor.Systems.GameRenderPass;
import StarSurvivor.Game.Views.HUDView;
import StarSurvivor.Game.Views.PauseView;
import StarSurvivor.Game.Views.GameOverView;
import StarSurvivor.Game.Views.UpgradeView;
import StarSurvivor.Game.Views.GameEndView;
import GameFramework.UI.Views.ViewManager;
import StarSurvivor.Game.Config;
import GameFramework.UI.UIStateMachine;
import StarSurvivor.UIFlow;

// 游戏场景类
export class GameScene : public Scene {
public:
    GameScene() : Scene("GameScene") {}
    
    bool Initialize() override {
        LogInfo("初始化游戏场景...");
        
        // 预加载游戏资源
        LogInfo("预加载游戏资源...");
        
        // 初始化游戏状态
        InitializeGameState();
        
        // 初始化剧情管理器
        StoryManager::GetInstance().Initialize();

        // 获取游戏内系统
        auto& coordinator = ECS::GetCoordinator();
        auto& systemManager = coordinator.GetSystemManager();
        gameManagerSystem = systemManager.GetSystem<GameManagerSystem>();
        uiSystem = systemManager.GetSystem<UISystem>();
        upgradeSystem = systemManager.GetSystem<UpgradeSystem>();
        renderSystem = systemManager.GetSystem<RenderSystem>();
        inputSystem = systemManager.GetSystem<InputSystem>();

        // 创建玩家
        CreatePlayer();
        
        // 初始化视图
        InitializeViews();

        // 初始化游戏渲染通道（背景/世界/血条/特效；单例共享）
        GameRenderPass::GetInstance().Initialize();

        // 初始化 UI 状态机（初始状态：游戏进行中；视图在场景激活时才应用可见集）
        uiState = BuildUIFlowStateMachine();
        uiState.TransitionTo(static_cast<int>(GameUIState::Playing));

        // 注册输入事件回调
        if (inputSystem) {
            inputSystem->SubscribeToKeyInputEvent([this](int keyCode) {
                if(IsActive()) {HandleKeyInput(keyCode); return false;}
                return true;
            });
        }

        auto& eventManager = coordinator.GetEventManager();
        // 事件订阅单次常驻：场景对象在 SceneManager 中常驻（从不销毁重建），
        // 首次 Initialize 订阅一次，RestartGame 后不再重复订阅，Destroy 也不取消——
        // 避免按事件类型取消订阅误删 GameManagerSystem 等系统对同一事件的订阅
        if (!eventSubscribed) {
            eventManager.Subscribe<GamePauseEvent>([this](ECS::EntityID, std::shared_ptr<GamePauseEvent> event) {
                if(IsActive()) {
                    uiState.TransitionTo(event->isPaused
                        ? static_cast<int>(GameUIState::Paused)
                        : static_cast<int>(GameUIState::Playing));
                    ApplyVisibleSet();
                }
            });
            eventManager.Subscribe<GameOverEvent>([this](ECS::EntityID, std::shared_ptr<GameOverEvent> event) {
                if(IsActive()) OnGameOverEvent(event -> score);
            });
            eventManager.Subscribe<GameResetEvent>([this](ECS::EntityID, std::shared_ptr<GameResetEvent> event) {
                if(IsActive()) RestartGame();
            });
            eventManager.Subscribe<ReturnToMainMenuEvent>([this](ECS::EntityID, std::shared_ptr<ReturnToMainMenuEvent> event) {
                if(IsActive())
                {
                    Destroy();
                    GetGameApplication().GetSceneManager().SetActiveScene("StartScene");
                }
            });
            eventManager.Subscribe<GameClearEvent>([this](ECS::EntityID, std::shared_ptr<GameClearEvent> event) {
                if(IsActive()) OnGameClearEvent(event->level);
            });
            eventSubscribed = true;
        }

        GetGameApplication().Render();//手动触发渲染以避免漏帧导致的窗口撕裂。
        
        return true;
    }
    
    void Update(float deltaTime) override {
        // 游戏场景更新逻辑
        if (gameState && !gameState->isGameOver && !gameState->isPaused) {
            // 游戏更新
            ECS::GetCoordinator().Update(deltaTime);
        }
        else ECS::GetCoordinator().GetEventManager().ProcessEvents();
        
        Scene::Update(deltaTime);
    }
    
    void Destroy() override {
        // 事件订阅保持常驻（单次订阅，见 Initialize），不在此取消——
        // 场景对象常驻 SceneManager，订阅生命周期与场景对象一致，且取消会误删系统订阅
        // 清理游戏场景资源
        LogInfo("清理游戏场景资源...");
        
        // 清理视图（移除本场景独占视图；Background 为跨场景共享视图）
        auto& viewManager = ViewManager::GetInstance();
        viewManager.RemoveViewByType<HUDView>();
        viewManager.RemoveViewByType<PauseView>();
        viewManager.RemoveViewByType<GameOverView>();
        viewManager.RemoveViewByType<UpgradeView>();
        viewManager.RemoveViewByType<GameEndView>();

        // 清理玩家资源
        if (player) {
            player.Destroy();
            player = GameObject{0}; // 重置玩家对象
        }
        
        // 重置视图指针
        hudView = nullptr;
        pauseView = nullptr;
        gameOverView = nullptr;
        gameEndView = nullptr;
        upgradeView = nullptr;
        
        // 清理游戏中所有实体：包括游戏状态
        ECS::GetCoordinator().DestroyAllEntities();
        
        // 重置游戏状态
        gameState = nullptr;
        gameStateEntity = ECS::INVALID_ENTITY_ID;
        
        // 重置升级选择状态
        showUpgradeSelection = false;
        upgradeOptions.clear();
    }
    
    void OnActivated() override {
        LogInfo("游戏场景被激活");
        // 状态机重放可见集（取代按游戏状态手动推导可见性）
        ApplyVisibleSet();
    }

    void OnUnactivated() override {
        LogInfo("游戏场景被取消激活");
        // 隐藏全部视图（场景未激活时不应渲染；游戏渲染通道随场景激活状态停用）
        if (hudView) hudView->SetVisible(false);
        if (pauseView) pauseView->SetVisible(false);
        if (upgradeView) upgradeView->SetVisible(false);
        if (gameOverView) gameOverView->SetVisible(false);
        if (gameEndView) gameEndView->SetVisible(false);
        // 场景取消激活时暂停游戏
        if (gameManagerSystem) {
            gameManagerSystem->Pause();
        }
    }

    void RenderGame(WinRTGraphicsContext* context) override {
        // 游戏渲染通道：背景星空 → 世界 → 血条 → 特效
        GameRenderPass::GetInstance().Render(context);
    }

    void RenderUI(WinRTGraphicsContext* context) override
    {
        // UI 渲染（HUD 与弹窗）
        uiSystem->Show(context);
    }

    void InitializeGameState() {
        auto& coordinator = ECS::GetCoordinator();
        
        // 创建游戏状态实体
        auto entityWeakPtr = ECS::GetCoordinator().CreateEntity();
        if (auto entityPtr = entityWeakPtr.lock()) {
            gameStateEntity = entityPtr->GetID();
            gameState = coordinator.AddComponent<GameStateComponent>(gameStateEntity);
        }
        
        if (gameState) {
            gameState->gameMode = GameStateComponent::GameMode::Survival;
            gameState->gameTime = 0;
            gameState->score = 0;
            // 难度取 GameManagerSystem 当前关卡的初始值（场景重建/重开时保持关卡难度）
            gameState->difficulty = 1.0f;
            if (auto gms = ECS::GetCoordinator().GetSystemManager().GetSystem<GameManagerSystem>()) {
                gameState->difficulty = gms->GetResetDifficulty();
            }

            // 初始化解锁内容
            gameState->unlockedShips["Guardian"] = true;
            gameState->unlockedWeapons["BasicLaser"] = true;
        }
    }
    
    void CreatePlayer() {
        // 创建玩家战机
        // 从玩家 Prefab 装配（外观/基础数值数据驱动；运行时配置保留代码覆盖）
        const auto screenSize = Screen::GetScreenSize();
        player = PrefabFactory::Instantiate(this, "Player_Fortress",
            screenSize.width / 2.0f, screenSize.height * 3.0f / 4.0f);
        player.SetName("Player");   // 敌机 AI 按名查找玩家（EnemyComponent::GetPlayer）

        if (player) {
            auto playerTransform = player.GetComponent<TransformComponent>();
            auto property = player.AddComponent<PropertyComponent>();
            auto weapon = player.AddComponent<WeaponComponent>();
            auto exp = player.AddComponent<ExperienceComponent>();
            auto collision = player.GetComponent<CollisionComponent>();
            auto physics = player.AddComponent<PhysicsComponent>();
            auto sprite = player.GetComponent<SpriteComponent>();
            auto playerShip = player.AddScriptComponent<PlayerShipComponent>();//最后加入保证正确启动（Prefab 不含脚本组件）
            

            if (property) {
                // 玩家数值集中配置（ConfigManager 单例）
                const auto& playerCfg = ConfigManager::GetInstance().GetConfig().player;
                property->AddProperty(PropertyType::Health, playerCfg.maxHealth);
                property->AddProperty(PropertyType::Energy, playerCfg.maxEnergy);
                property->AddProperty(PropertyType::Attack, playerCfg.attack);
                property->AddProperty(PropertyType::Defense, playerCfg.defense);
                property->AddProperty(PropertyType::Speed, playerCfg.moveSpeed);
            }
            
            if (playerShip) {
                playerShip->shipType = PlayerShipComponent::ShipType::Fortress;
                playerShip->moveSpeed = ConfigManager::GetInstance().GetConfig().player.moveSpeed;
                playerShip->onPlayerDeath = [this]() {
                    OnPlayerDeath();
                };
            }

            if (weapon && playerShip) {
                const auto& weaponCfg = ConfigManager::GetInstance().GetConfig().weapon;
                weapon->weaponType = WeaponComponent::WeaponType::BasicLaser;
                weapon->fireMode = WeaponComponent::FireMode::Octo;
                weapon->damage = weaponCfg.damage;
                weapon->fireRate = weaponCfg.fireRate;
                weapon->bulletSpeed = weaponCfg.bulletSpeed;
                weapon->friendly = true;
            }
            
            if (exp) {
                exp->baseRequired = 100.0f;
                exp->onLevelUp = [this](int level) {
                    OnPlayerLevelUp(level);
                };
            }
            
            if (collision) {
                collision->size = SizeF(32, 32);
            }

            if (playerShip) {
                playerShip->AddWeapon(weapon);
                playerShip->normalColor = ColorF::FromRGB(80, 80, 80);
            }
        }
    }
    
    void InitializeViews() {
        auto& viewManager = ViewManager::GetInstance();

        // 使用新的注册方法为场景注册视图
        hudView = viewManager.RegisterView<HUDView>(ViewManager::ViewLayer::UI);
        pauseView = viewManager.RegisterView<PauseView>(ViewManager::ViewLayer::Popup);
        gameOverView = viewManager.RegisterView<GameOverView>(ViewManager::ViewLayer::Popup);
        upgradeView = viewManager.RegisterView<UpgradeView>(ViewManager::ViewLayer::Popup);
        gameEndView = viewManager.RegisterView<GameEndView>(ViewManager::ViewLayer::Popup);

        // 设置升级视图回调
        if (upgradeView) {
            upgradeView->SetSelectCallback([this](int index) {
                SelectUpgrade(index);
            });
        }

        viewManager.Resize();
    }
    
    void OnPlayerLevelUp(int level) {
        // 游戏已结束/通关时不再弹升级（与 GameClear/GameOver 同时触发时结束优先）
        if (gameState && (gameState->isGameOver || gameState->isGameClear)) return;
        // 显示升级选项
        if (upgradeSystem && upgradeView) {
            // 从UpgradeSystem获取升级选项
            auto options = upgradeSystem->GetUpgradeOptions(level);
            
            // 保存升级选项
            upgradeOptions = options;
            
            // 设置升级选项
            upgradeView->SetUpgradeOptions(options);
            
            // 触发升级选择（进入升级状态，暂停游戏）
            showUpgradeSelection = true;
            uiState.TransitionTo(static_cast<int>(GameUIState::Upgrade));
            ApplyVisibleSet();
            
            // 暂停游戏
            if (gameManagerSystem) {
                gameManagerSystem->Pause();
            }
        }
    }
    
    void OnPlayerDeath() {
        // 游戏结束逻辑
        if (gameManagerSystem) {
            gameManagerSystem->GameOver();
        }
        
        // 保存进度
        SaveGameProgress();
    }
    
    void HandleKeyInput(int keyCode) {
        if (gameManagerSystem) {
            // 处理按键事件
            if (keyCode == VK_ESCAPE) {
                // 切换暂停状态：仅允许 Playing/Paused 之间切换；
                // 升级弹窗/游戏结束/通关等覆盖层状态下忽略 ESC，
                // 避免非法状态迁移把结束界面误关（如 GameClear 无 →Paused 迁移，却可 →Playing）
                auto state = uiState.GetState();
                if (state == static_cast<int>(GameUIState::Playing) ||
                    state == static_cast<int>(GameUIState::Paused)) {
                    if (gameManagerSystem->IsPaused()) {
                        gameManagerSystem->Resume();
                    } else {
                        gameManagerSystem->Pause();
                    }
                }
            } else if (keyCode == 'T') {
                // 重新开始游戏
                gameManagerSystem->ResetGame();
            } else if (showUpgradeSelection && keyCode >= '1' && keyCode <= '3') {
                // 处理升级选择
                int index = keyCode - '1';
                SelectUpgrade(index);
            }
        }
    }

    void OnGameOverEvent(int finalScore)
    {
        // 取消待选升级（升级与死亡同时触发时结束优先，避免升级弹窗盖住结束界面）
        showUpgradeSelection = false;
        if(gameOverView)
        {
            gameOverView->SetScore(finalScore);
        }
        uiState.TransitionTo(static_cast<int>(GameUIState::GameOver));
        ApplyVisibleSet();
    }

    void OnGameClearEvent(int level)
    {
        // 取消待选升级（升级与通关同时触发时通关优先）
        showUpgradeSelection = false;
        if (gameState && gameEndView) {
            gameEndView->SetLevel(level);
            gameEndView->SetScore(gameState->score);
        }
        uiState.TransitionTo(static_cast<int>(GameUIState::GameClear));
        ApplyVisibleSet();
    }
    
    // 应用状态机可见集：按视图名设置可见性
    void ApplyVisibleSet() {
        auto visible = uiState.ComputeVisibleSet();
        auto isVisible = [&visible](const std::string& name) {
            return std::find(visible.begin(), visible.end(), name) != visible.end();
        };
        if (hudView) hudView->SetVisible(isVisible("HUD"));
        if (pauseView) pauseView->SetVisible(isVisible("Pause"));
        if (upgradeView) upgradeView->SetVisible(isVisible("Upgrade"));
        if (gameOverView) gameOverView->SetVisible(isVisible("GameOver"));
        if (gameEndView) gameEndView->SetVisible(isVisible("GameEnd"));
    }

    void SelectUpgrade(int index) {
        // 游戏已结束/通关时放弃升级恢复（结束状态优先，不回到 Playing）
        if (gameState && (gameState->isGameOver || gameState->isGameClear)) {
            showUpgradeSelection = false;
            return;
        }

        // 应用选择的升级
        if (upgradeSystem && player && index >= 0 && index < upgradeOptions.size()) {
            const auto& option = upgradeOptions[index];
            upgradeSystem->ApplyUpgrade(&player, option);
        }

        showUpgradeSelection = false;

        // 恢复游戏（返回游戏状态）
        uiState.TransitionTo(static_cast<int>(GameUIState::Playing));
        ApplyVisibleSet();
        if (gameManagerSystem) {
            gameManagerSystem->Resume();
        }
    }
    
    void SaveGameProgress() {
        if (!gameState) return;
        
        LogInfo("保存游戏进度...");
        
        // 保存最高分数
        // 保存解锁内容
        // 保存到文件
        // 这里可以实现具体的保存逻辑，例如写入JSON文件
    }
    
    void RestartGame() {
        // 清理场景
        Destroy();
        
        // 重新初始化
        BaseInitialize();
        
        // 激活
        OnActivated();
    }

private:
    // 游戏状态
    ECS::EntityID gameStateEntity;
    std::shared_ptr<GameStateComponent> gameState;
    
    // 玩家
    GameObject player;

    // 升级选择
    bool showUpgradeSelection = false;

    // UI 状态机（离散状态驱动视图可见性）
    UIStateMachine uiState;

    // 事件订阅已注册（单次订阅常驻，防止场景重建后重复订阅）
    bool eventSubscribed = false;

    // 视图（游戏渲染通道之外：HUD 与弹窗）
    std::shared_ptr<PauseView> pauseView;
    std::shared_ptr<GameOverView> gameOverView;
    std::shared_ptr<HUDView> hudView;
    std::shared_ptr<UpgradeView> upgradeView;
    std::shared_ptr<GameEndView> gameEndView;

    
    // 升级选项
    std::vector<UpgradeOption> upgradeOptions;

    // 系统
    std::shared_ptr<GameManagerSystem> gameManagerSystem = nullptr;
    std::shared_ptr<UISystem> uiSystem = nullptr;
    std::shared_ptr<UpgradeSystem> upgradeSystem = nullptr;
    std::shared_ptr<RenderSystem> renderSystem = nullptr;
    std::shared_ptr<InputSystem> inputSystem = nullptr;
};
