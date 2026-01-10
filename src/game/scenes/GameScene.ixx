// GameScene.ixx
module;

#include "../../pch.h"

export module StarSurvivor.Game.Scenes:GameScene;

import Logger;
import Framework;
import Framework.Scene;
import Framework.GameObject;
import GameFramework;
import StarSurvivor.Events;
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
import StarSurvivor.Systems.RenderSystem;
import StarSurvivor.Systems.InputSystem;
import StarSurvivor.Game.Views;

// 游戏场景类
export class GameScene : public Scene {
public:
    GameScene() : Scene("GameScene") {}
    
    bool Initialize() override {
        LOG_INFO("初始化游戏场景...");
        
        // 初始化游戏状态
        InitializeGameState();
        
        // 初始化剧情管理器
        StoryManager::GetInstance().Initialize();

        // 获取游戏内系统
        auto& systemManager = ECS::GetCoordinator().GetSystemManager();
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
        
        return true;
    }
    
    void Update(float deltaTime) override {
        // 游戏场景更新逻辑
        if (gameState && !gameState->isGameOver && !gameState->isPaused) {
            // 更新游戏状态
            UpdateGameState(deltaTime);
        }
        
        // 更新视图动画
        auto& viewManager = ViewManager::GetInstance();
        viewManager.UpdateAnimations(deltaTime);
        
        // 游戏更新
        ECS::GetCoordinator().Update(deltaTime);
    }
    
    void Destroy() override {
        // 清理游戏场景资源
        LOG_INFO("清理游戏场景资源...");
        
        // 清理视图
        auto& viewManager = ViewManager::GetInstance();
        viewManager.ClearAllViews();

        // 清理玩家资源
        if (player) {
            player.Destroy();
        }
        
        // 清理游戏中所有实体：包括游戏状态
        ECS::GetCoordinator().DestoryAllEntities();
    }
    
    void OnActivated() override {
        LOG_INFO("游戏场景被激活");
        // 场景激活时的逻辑
        // 例如：恢复视图、继续游戏逻辑等
        auto& viewManager = ViewManager::GetInstance();
        if (backgroundView) {
            backgroundView->SetVisible(true);
        }
        if (healthBarView) {
            healthBarView->SetVisible(true);
        }
        if (effectView) {
            effectView->SetVisible(true);
        }
        if (uhdView) {
            uhdView->SetVisible(true);
        }
        // 如果游戏已经结束，显示游戏结束界面
        if (gameState && gameState->isGameOver && gameOverView) {
            gameOverView->SetVisible(true);
        }
        // 如果游戏暂停，显示暂停界面
        if (gameState && gameState->isPaused && pauseView) {
            pauseView->SetVisible(true);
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
        if (uhdView) {
            uhdView->SetVisible(false);
        }
        // 暂停游戏
        if (gameManagerSystem) {
            gameManagerSystem->Pause();
        }
    }

    void Render(WinRTGraphicsContext* context)
    {
        Scene::Render(context);
        renderSystem->Render(context, GetMainCamera().GetComponent<CameraComponent>().get());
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
        player = CreateSprite("Player", ColorF::FromRGB(0, 120, 255), 32, 32);
        
        if (player) {
            auto playerTransform = player.GetComponent<TransformComponent>();
            auto property = player.AddComponent<PropertyComponent>();
            auto weapon = player.AddComponent<WeaponComponent>();
            auto exp = player.AddComponent<ExperienceComponent>();
            auto collision = player.AddComponent<CollisionComponent>();
            auto physics = player.AddComponent<PhysicsComponent>();
            auto playerShip = player.AddScriptComponent<PlayerShipComponent>();//最后加入保证正确启动
            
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
                playerShip->shipType = PlayerShipComponent::ShipType::Guardian;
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
                weapon->damage = 10.0f;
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
        }
    }
    
    void InitializeViews() {
        auto& viewManager = ViewManager::GetInstance();
        viewManager.Initialize();
        
        // 创建并初始化所有视图
        backgroundView = std::make_shared<BackgroundView>();
        pauseView = std::make_shared<PauseView>();
        gameOverView = std::make_shared<GameOverView>();
        healthBarView = std::make_shared<HealthBarView>();
        effectView = std::make_shared<EffectView>();
        uhdView = std::make_shared<HUDView>();
        
        // 初始化视图
        backgroundView->Initialize();
        pauseView->Initialize();
        gameOverView->Initialize();
        healthBarView->Initialize();
        effectView->Initialize();
        uhdView->Initialize();
        
        // 设置初始可见性
        backgroundView->SetVisible(true);
        pauseView->SetVisible(false);
        gameOverView->SetVisible(false);
        healthBarView->SetVisible(true);
        effectView->SetVisible(true);
        uhdView->SetVisible(true);
        
        // 添加到视图管理器，设置层级
        viewManager.AddView(std::static_pointer_cast<BaseView>(backgroundView), ViewManager::ViewLayer::Background);
        viewManager.AddView(std::static_pointer_cast<BaseView>(healthBarView), ViewManager::ViewLayer::Game);
        viewManager.AddView(std::static_pointer_cast<BaseView>(uhdView), ViewManager::ViewLayer::UI);
        viewManager.AddView(std::static_pointer_cast<BaseView>(pauseView), ViewManager::ViewLayer::Popup);
        viewManager.AddView(std::static_pointer_cast<BaseView>(gameOverView), ViewManager::ViewLayer::Popup);
        viewManager.AddView(std::static_pointer_cast<BaseView>(effectView), ViewManager::ViewLayer::Effect);
    }
    
    void SetupUICallbacks() {
        // 设置UI事件回调
        LOG_INFO("设置UI事件回调...");
        
        //if (uiSystem) {
            // 这里可以设置UI系统的回调函数
            // 例如：按钮点击、菜单选择等
        //}
    }
    
    void UpdateGameState(float deltaTime) {
        if (!gameState) return;
        
        gameState->difficulty += (deltaTime / 300.0f); // 每5分钟难度+1
    }
    
    void OnPlayerLevelUp(int level) {
        // 显示升级选项
        if (upgradeSystem) {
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
                        if (pauseView) {
                            pauseView->SetVisible(false);
                        }
                    } else {
                        gameManagerSystem->Pause();
                        if (pauseView) {
                            pauseView->SetVisible(true);
                        }
                }
            } else if (keyCode == 'T') {
                // 重新开始游戏
                RestartGame();
            } else if (showUpgradeSelection && keyCode >= '1' && keyCode <= '3') {
                // 处理升级选择
                int index = keyCode - '1';
                SelectUpgrade(index);
            }
        }
    }
    
    void SelectUpgrade(int index) {
        // 应用选择的升级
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
    
    void RestartGame() {
        // 重置游戏状态
        if (gameManagerSystem) {
            gameManagerSystem->ResetGame();
        }
        
        // 清理场景
        Destroy();
        
        // 重新初始化
        Initialize();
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
    std::shared_ptr<BaseView> backgroundView;
    std::shared_ptr<BaseView> pauseView;
    std::shared_ptr<BaseView> gameOverView;
    std::shared_ptr<BaseView> healthBarView;
    std::shared_ptr<BaseView> uhdView;
    std::shared_ptr<BaseView> effectView;

    // 系统
    std::shared_ptr<GameManagerSystem> gameManagerSystem = nullptr;
    std::shared_ptr<UISystem> uiSystem = nullptr;
    std::shared_ptr<UpgradeSystem> upgradeSystem = nullptr;
    std::shared_ptr<RenderSystem> renderSystem = nullptr;
    std::shared_ptr<InputSystem> inputSystem = nullptr;
};
