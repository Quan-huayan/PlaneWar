// GameScene.ixx
module;

#include "depend.h"
#include "macros.h"

export module StarSurvivor.Game.Scenes:GameScene;

import Logger;
import Framework;
import Framework.Scene;
import Framework.GameObject;
import GameFramework;
import StarSurvivor.Events;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Components.CameraComponent;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Components.TransformComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.PhysicsComponent;
import StarSurvivor.Components.ExperienceComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.CollisionComponent;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Systems.StorySystem;
import StarSurvivor.Systems.UISystem;
import StarSurvivor.Systems.UpgradeSystem;
import StarSurvivor.Systems.UpgradeTypes;
import StarSurvivor.Systems.RenderSystem;
import StarSurvivor.Systems.InputSystem;
import StarSurvivor.Systems.Story.StoryManager;
import StarSurvivor.Game.Views;
import StarSurvivor.Systems.Tools.EntityFactory;

// 游戏场景类
export class GameScene : public Scene {
public:
    GameScene() : Scene("GameScene") {}
    
    bool Initialize() override {
        LOG_INFO("初始化游戏场景...");
        
        // 预加载游戏资源
        LOG_INFO("预加载游戏资源...");
        EntityFactory::PreloadEnemyResources();
        EntityFactory::PreloadOtherResources();
        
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
        
        // 设置UI回调
        SetupUICallbacks();
        
        // 注册输入事件回调
        if (inputSystem) {
            inputSystem->SubscribeToKeyInputEvent([this](int keyCode) {
                if(IsActive()) {HandleKeyInput(keyCode); return false;}
                return true;
            });
        }

        auto& eventManager = coordinator.GetEventManager();
        eventManager.Subscribe<GamePauseEvent>([this](ECS::EntityID, std::shared_ptr<GamePauseEvent> event) {
            if(IsActive()) OnGamePauseEvent(event -> isPaused);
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
                GetGameFramework().GetSceneManager().SetActiveScene("StartScene");
            }
        });

        eventManager.Subscribe<GameClearEvent>([this](ECS::EntityID, std::shared_ptr<GameClearEvent> event) {
            if(IsActive()) OnGameClearEvent(event->level);
        });

        GetGameFramework().Render();//手动触发渲染以避免漏帧导致的窗口撕裂。
        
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
        // 取消事件订阅
        auto& eventManager = ECS::GetCoordinator().GetEventManager();
        eventManager.Unsubscribe<GamePauseEvent>();
        eventManager.Unsubscribe<GameOverEvent>();
        eventManager.Unsubscribe<GameResetEvent>();
        eventManager.Unsubscribe<GameClearEvent>();
        
        // 清理游戏场景资源
        LOG_INFO("清理游戏场景资源...");
        
        // 清理视图（只注销当前场景的视图）
        auto& viewManager = ViewManager::GetInstance();
        viewManager.UnregisterViewsForScene(GetName());

        // 清理玩家资源
        if (player) {
            player.Destroy();
            player = GameObject{0}; // 重置玩家对象
        }
        
        // 重置视图指针
        backgroundView = nullptr;
        gameView = nullptr;
        healthBarView = nullptr;
        hudView = nullptr;
        pauseView = nullptr;
        gameOverView = nullptr;
        gameEndView = nullptr;
        effectView = nullptr;
        upgradeView = nullptr;
        
        // 清理游戏中所有实体：包括游戏状态
        ECS::GetCoordinator().DestoryAllEntities();
        
        // 重置游戏状态
        gameState = nullptr;
        gameStateEntity = ECS::INVALID_ENTITY_ID;
        
        // 重置升级选择状态
        showUpgradeSelection = false;
        upgradeOptions.clear();
    }
    
    void OnActivated() override {
        LOG_INFO("游戏场景被激活");
        // 场景激活时的逻辑
        // 例如：恢复视图、继续游戏逻辑等
        auto& viewManager = ViewManager::GetInstance();
        if (backgroundView) {
            backgroundView->SetVisible(true);
        }
        if (gameView) {
            gameView->SetVisible(true);
        }
        if (healthBarView) {
            healthBarView->SetVisible(true);
        }
        if (effectView) {
            effectView->SetVisible(true);
        }
        if (hudView) {
            hudView->SetVisible(true);
        }
        // 如果游戏已经结束，显示相应的结束界面
        if (gameState && gameState->isGameOver) {
            if (gameState->isGameClear && gameEndView) {
                gameEndView->SetVisible(true);
            } else if (gameOverView) {
                gameOverView->SetVisible(true);
            }
        }
        // 如果游戏暂停，显示暂停界面
        if (gameState && gameState->isPaused && pauseView) {
            pauseView->SetVisible(true);
        }
        // 如果正在显示升级选项，显示升级界面
        if (showUpgradeSelection && upgradeView) {
            upgradeView->SetVisible(true);
        }
    }
    
    void OnUnactivated() override {
        LOG_INFO("游戏场景被取消激活");
        // 场景取消激活时的逻辑
        // 例如：隐藏视图、暂停游戏等
        auto& viewManager = ViewManager::GetInstance();
        if (backgroundView) {
            backgroundView->SetVisible(false);
        }
        if (gameView) {
            gameView->SetVisible(false);
        }
        if (pauseView) {
            pauseView->SetVisible(false);
        }
        if (gameOverView) {
            gameOverView->SetVisible(false);
        }
        if (healthBarView) {
            healthBarView->SetVisible(false);
        }
        if (effectView) {
            effectView->SetVisible(false);
        }
        if (hudView) {
            hudView->SetVisible(false);
        }
        if (upgradeView) {
            upgradeView->SetVisible(false);
        }
        if (gameEndView) {
            gameEndView->SetVisible(false);
        }
        // 暂停游戏
        if (gameManagerSystem) {
            gameManagerSystem->Pause();
        }
    }

    void Render(WinRTGraphicsContext* context)
    {
        // 然后渲染UI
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
            gameState->difficulty = 1.0f;
            
            // 初始化解锁内容
            gameState->unlockedShips["Guardian"] = true;
            gameState->unlockedWeapons["BasicLaser"] = true;
        }
    }
    
    void CreatePlayer() {
        // 创建玩家战机
        player = CreateSprite("Player", ColorF::FromRGB(80, 80, 80), 32, 32);
        
        if (player) {
            auto playerTransform = player.GetComponent<TransformComponent>();
            auto property = player.AddComponent<PropertyComponent>();
            auto weapon = player.AddComponent<WeaponComponent>();
            auto exp = player.AddComponent<ExperienceComponent>();
            auto collision = player.AddComponent<CollisionComponent>();
            auto physics = player.AddComponent<PhysicsComponent>();
            auto sprite = player.GetComponent<SpriteComponent>();
            auto playerShip = player.AddScriptComponent<PlayerShipComponent>();//最后加入保证正确启动
            
            if (sprite) {
                // 使用资源管理器加载精灵
                sprite->SetAsset("Player");
            }
            
            if (playerTransform) {
                playerTransform->SetPosition({WINDOW_WIDTH/2, WINDOW_HEIGHT*3/4}); // 底部居中
            }

            if (property) {
                property->AddProperty(PropertyType::Health, 100.0f);
                property->AddProperty(PropertyType::Energy, 50.0f);
                property->AddProperty(PropertyType::Attack, 10.0f);
                property->AddProperty(PropertyType::Defense, 5.0f);
                property->AddProperty(PropertyType::Speed, 300.0f);
            }
            
            if (playerShip) {
                playerShip->shipType = PlayerShipComponent::ShipType::Fortress;
                playerShip->moveSpeed = 300.0f;
                playerShip->onPlayerDeath = [this]() {
                    OnPlayerDeath();
                };
            }
            
            if (health) {
                health->AddProperty(PropertyType::Health, 100.0f);
            }
            
            if (weapon && playerShip) {
                weapon->weaponType = WeaponComponent::WeaponType::BasicLaser;
                weapon->fireMode = WeaponComponent::FireMode::Octo;
                weapon->damage = 30.0f;
                weapon->fireRate = 3.0f;
                weapon->bulletSpeed = 500.0f;
                weapon->friendly = true;
                playerShip->AddWeapon(weapon);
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
        backgroundView = viewManager.RegisterViewForScene<BackgroundView>(GetName(), ViewManager::ViewLayer::Background);
        gameView = viewManager.RegisterViewForScene<GameView>(GetName(), ViewManager::ViewLayer::Game, GetMainCamera().GetComponent<CameraComponent>());
        healthBarView = viewManager.RegisterViewForScene<HealthBarView>(GetName(), ViewManager::ViewLayer::Game);
        hudView = viewManager.RegisterViewForScene<HUDView>(GetName(), ViewManager::ViewLayer::UI);
        pauseView = viewManager.RegisterViewForScene<PauseView>(GetName(), ViewManager::ViewLayer::Popup);
        gameOverView = viewManager.RegisterViewForScene<GameOverView>(GetName(), ViewManager::ViewLayer::Popup);
        effectView = viewManager.RegisterViewForScene<EffectView>(GetName(), ViewManager::ViewLayer::Effect);
        upgradeView = viewManager.RegisterViewForScene<UpgradeView>(GetName(), ViewManager::ViewLayer::Popup);
        gameEndView = viewManager.RegisterViewForScene<GameEndView>(GetName(), ViewManager::ViewLayer::Popup);

        // 设置升级视图回调
        if (upgradeView) {
            upgradeView->SetSelectCallback([this](int index) {
                SelectUpgrade(index);
            });
        }

        viewManager.Resize();
    }
    
    void SetupUICallbacks() {
        // 设置UI事件回调
        LOG_INFO("设置UI事件回调...");
        
        //if (uiSystem) {
            // 这里可以设置UI系统的回调函数
            // 例如：按钮点击、菜单选择等
        //}
    }
    
    void OnPlayerLevelUp(int level) {
        // 显示升级选项
        if (upgradeSystem && upgradeView) {
            // 从UpgradeSystem获取升级选项
            auto options = upgradeSystem->GetUpgradeOptions(level);
            
            // 保存升级选项
            upgradeOptions = options;
            
            // 设置升级选项
            upgradeView->SetUpgradeOptions(options);
            
            // 显示升级视图
            upgradeView->SetVisible(true);
            
            // 触发升级选择
            showUpgradeSelection = true;
            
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
        
        // 显示游戏结束界面
        if (gameOverView) {
            gameOverView->SetVisible(true);
        }
        
        // 保存进度
        SaveGameProgress();
    }
    
    void HandleKeyInput(int keyCode) {
        if (gameManagerSystem) {
            // 处理按键事件
            if (keyCode == VK_ESCAPE) {
                // 切换暂停状态
                if (gameManagerSystem->IsPaused()) {
                    gameManagerSystem->Resume();
                } else {
                    gameManagerSystem->Pause();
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

    void OnGamePauseEvent(bool isPaused)
    {
        if (isPaused) {
            if(showUpgradeSelection)
            {
            }
            if (pauseView) {
                pauseView->SetVisible(true);
            }
        } else {
            if (pauseView) {
                pauseView->SetVisible(false);
            }
        }
    }

    void OnGameOverEvent(int finalScore)
    {
        if(gameOverView)
        {
            gameOverView->SetScore(finalScore);
            gameOverView->SetVisible(true);
        }
    }

    void OnGameClearEvent(int level)
    {
        if (gameState && gameEndView) {
            gameEndView->SetLevel(level);
            gameEndView->SetScore(gameState->score);
            gameEndView->SetVisible(true);
        }
    }
    
    void SelectUpgrade(int index) {
        // 应用选择的升级
        if (upgradeSystem && player && index >= 0 && index < upgradeOptions.size()) {
            const auto& option = upgradeOptions[index];
            upgradeSystem->ApplyUpgrade(&player, option);
        }
        
        // 隐藏升级视图
        if (upgradeView) {
            upgradeView->SetVisible(false);
        }
        
        showUpgradeSelection = false;
        
        // 恢复游戏
        if (gameManagerSystem) {
            gameManagerSystem->Resume();
        }
    }
    
    void SaveGameProgress() {
        if (!gameState) return;
        
        LOG_INFO("保存游戏进度...");
        
        // 保存最高分数
        // 保存解锁内容
        // 保存到文件
        // 这里可以实现具体的保存逻辑，例如写入JSON文件
    }
    
    // 生成升级选项
    std::vector<UpgradeOption> GenerateUpgradeOptions() {
        std::vector<UpgradeOption> options;
        
        // 生成一些升级选项
        UpgradeOption option1;
        option1.type = UpgradeType::WeaponDamage;
        option1.name = L"伤害提升";
        option1.description = L"提升20%的武器伤害";
        option1.value = 0.2f;
        options.push_back(option1);
        
        UpgradeOption option2;
        option2.type = UpgradeType::HealthIncrease;
        option2.name = L"生命提升";
        option2.description = L"生命值上限增加25%";
        option2.value = 0.25f;
        options.push_back(option2);
        
        UpgradeOption option3;
        option3.type = UpgradeType::MovementSpeed;
        option3.name = L"疾风奔驰";
        option3.description = L"移动速度提升15%";
        option3.value = 0.15f;
        options.push_back(option3);
        
        // 保存生成的选项
        upgradeOptions = options;
        
        return options;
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
    std::shared_ptr<PropertyComponent> health;
    
    // 升级选择
    bool showUpgradeSelection = false;
    
    // 视图
    std::shared_ptr<BackgroundView> backgroundView;
    std::shared_ptr<PauseView> pauseView;
    std::shared_ptr<GameView> gameView;
    std::shared_ptr<GameOverView> gameOverView;
    std::shared_ptr<HealthBarView> healthBarView;
    std::shared_ptr<HUDView> hudView;
    std::shared_ptr<EffectView> effectView;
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
