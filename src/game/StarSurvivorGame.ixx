// StarSurvivorGame.h
module;

#include "pch.h"

export module StarSurvivor.Game;

// 注意它只负责游戏流程和系统协调

import <memory>;
import <vector>;
import Logger;
import Framework;
import Framework.GameObject;
import Framework.Scene;
import GameFramework;
import StarSurvivor.Events;
import StarSurvivor.Game.Scenes;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Systems.CollisionSystem;
import StarSurvivor.Systems.EnemySpawnSystem;
import StarSurvivor.Systems.UISystem;
import StarSurvivor.Systems.UpgradeSystem;
import StarSurvivor.Systems.StorySystem;
import StarSurvivor.Systems.PickupSystem;
import StarSurvivor.Systems.EffectSystem;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.ExperienceComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.MissileComponent;
import StarSurvivor.Components.AudioComponent;

export class StarSurvivorGame : public Game {
public:
    bool Initialize() override {
        // 注册场景切换事件监听
        auto& eventManager = ECS::GetCoordinator().GetEventManager();
        eventManager.Subscribe<SceneChangeEvent>([this](ECS::EntityID entity, std::shared_ptr<SceneChangeEvent> event) {
            HandleSceneChange(event->sceneName);
        });
        
        // 注册游戏开始事件监听
        eventManager.Subscribe<GameStartEvent>([this](ECS::EntityID entity, std::shared_ptr<GameStartEvent> event) {
            HandleGameStart(event->level);
        });

        auto& coordinator = ECS::GetCoordinator();
        coordinator.RegisterComponent<PropertyComponent>();
        coordinator.RegisterComponent<WeaponComponent>();
        coordinator.RegisterComponent<BulletComponent>();
        coordinator.RegisterComponent<MissileComponent>();
        coordinator.RegisterComponent<EnemyComponent>();
        coordinator.RegisterComponent<GameStateComponent>();
        coordinator.RegisterComponent<ExperienceComponent>();
        coordinator.RegisterComponent<PlayerShipComponent>();

        InitializeSystems();
        
        // 初始化背景音乐
        backgroundMusic = std::make_shared<MusicComponent>(L"assets/audio/background_music.wav");
        backgroundMusic->SetVolume(0.3f);
        backgroundMusic->Play(); // 循环播放
        //backgroundMusic->Play(true); // 循环播放
        
        // 创建场景
        CreateScenes();
        
        return true;
    }
    
    void HandleSceneChange(const std::string& sceneName) {
        LOG_INFO("场景切换到: " + sceneName);
        auto scene = GetGameFramework().GetCurrentScene();
        if (scene) {
            // TODO
        }
    }
    
    void HandleGameStart(int level) {
        LOG_INFO("游戏开始...");
        // 切换到游戏场景
        ECS::GetCoordinator().GetSystemManager().GetSystem<GameManagerSystem>()->ResetGame();
        GetGameFramework().GetSceneManager().SetActiveScene("GameScene");
        ECS::GetCoordinator().GetSystemManager().GetSystem<GameManagerSystem>()->GetGlobalGameState()->difficulty = level * 0.5f + 1.0f;
    }
    
    void RenderPrepare(WinRTGraphicsContext* context) override {
        // 渲染准备工作
    }
    
private:
    void CreateScenes() {
        auto& sceneManager = GetGameFramework().GetSceneManager();
        
        // 创建开始场景
        auto startScene = sceneManager.CreateScene<StartScene>("StartScene");
        if (startScene) {
            LOG_INFO("创建开始场景成功");
        }
        
        // 创建选关场景
        auto levelSelectScene = sceneManager.CreateScene<LevelSelectScene>("LevelSelectScene");
        if (levelSelectScene) {
            LOG_INFO("创建选关场景成功");
        }
        
        // 创建游戏场景
        auto gameScene = sceneManager.CreateScene<GameScene>("GameScene");
        if (gameScene) {
            LOG_INFO("创建游戏场景成功");
        }
        
        // 设置开始场景为默认场景
        sceneManager.SetActiveScene("StartScene");
        LOG_INFO("默认场景设置为开始场景");
    }

    void InitializeSystems() {
        auto& coordinator = ECS::GetCoordinator();
        
        // 注册并初始化系统
        RegisterAndInitializeSystem<UpgradeSystem>(upgradeSystem);
        RegisterAndInitializeSystem<EnemySpawnSystem>(enemySpawnSystem);
        RegisterAndInitializeSystem<CollisionSystem>(collisionSystem);
        RegisterAndInitializeSystem<UISystem>(uiSystem);
        RegisterAndInitializeSystem<PickupSystem>(pickupSystem);
        RegisterAndInitializeSystem<EffectSystem>(effectSystem);
    }
    
    // 通用系统注册和初始化方法
    template<typename SystemType>
    void RegisterAndInitializeSystem(std::shared_ptr<SystemType>& systemPtr) {
        auto& coordinator = ECS::GetCoordinator();
        systemPtr = coordinator.RegisterSystem<SystemType>();
        if (systemPtr) {
            systemPtr->Initialize();
        }
    }
    
private:
    // 系统
    std::shared_ptr<UpgradeSystem> upgradeSystem;
    std::shared_ptr<EnemySpawnSystem> enemySpawnSystem;
    std::shared_ptr<CollisionSystem> collisionSystem;
    std::shared_ptr<UISystem> uiSystem;
    std::shared_ptr<PickupSystem> pickupSystem;
    std::shared_ptr<EffectSystem> effectSystem;
    
    // 音频组件
    std::shared_ptr<MusicComponent> backgroundMusic;
};