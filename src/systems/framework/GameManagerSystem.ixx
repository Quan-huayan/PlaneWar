export module StarSurvivor.Systems.GameManagerSystem;

import <memory>;
import Framework;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Events;
import StarSurvivor.Systems.EnemySpawnSystem;

// 游戏管理器系统
export class GameManagerSystem : public ECS::System {
public:
    void Initialize() override {
        RequireComponent<GameStateComponent>();
        fpsTimer = 0.0f;
        frameCount = 0;
        fps = 0;

        //注册Notice事件回调
        eventManager->Subscribe<GameStartEvent>([this](ECS::EntityID entityID, std::shared_ptr<GameStartEvent> event)
        {
            int level = event->level;
            resetDifficulty = 1.0f + level * 0.5f;
            auto gameState = GetGlobalGameState();
            if (gameState) {
                //ResetGame();
                
                // 加载对应关卡的敌人配置
                auto enemySpawnSystem = ECS::GetCoordinator().GetSystemManager().GetSystem<EnemySpawnSystem>();
                if (enemySpawnSystem) {
                    enemySpawnSystem->SetCurrentLevel(level);
                    enemySpawnSystem->LoadLevelConfig(level);
                }
            }
        });

        eventManager->Subscribe<GameResetEvent>([this](ECS::EntityID entityID, std::shared_ptr<GameResetEvent> event)
        {
            auto gameState = GetGlobalGameState();
            if (gameState) {
                gameState->gameTime = 0;
                gameState->score = 0;
                gameState->enemiesKilled = 0;
                gameState->bossesDefeated = 0;
                gameState->difficulty = resetDifficulty;
                gameState->isPaused = false;
                gameState->isGameOver = false;
                gameState->isBossActive = false;
            }
        });

        eventManager->Subscribe<GamePauseEvent>([this](ECS::EntityID entityID, std::shared_ptr<GamePauseEvent> event)
        {
            auto gameState = GetGlobalGameState();
            if (gameState) {
                gameState->isPaused = event -> isPaused;
            }
        });

        eventManager->Subscribe<GameOverEvent>([this](ECS::EntityID entityID, std::shared_ptr<GameOverEvent> event)
        {
            auto gameState = GetGlobalGameState();
            if (gameState) {
                gameState->isGameOver = true;
                gameState->isPaused = true;
            }
        });
    }
    
    void Update(float deltaTime) override {
        // 更新所有游戏状态组件
        auto entities = GetEntities();
        for (auto entity : entities) {
            auto gameState = ECS::GetCoordinator().GetComponent<GameStateComponent>(entity);
            if (gameState && !gameState->isPaused) {
                gameState->gameTime += deltaTime;
                gameState->difficulty += (deltaTime / 300.0f); // 每5分钟难度+1
            }
        }
        
        // 计算FPS
        frameCount++;
        fpsTimer += deltaTime;
        if (fpsTimer >= 1.0f) {
            fps = frameCount;
            frameCount = 0;
            fpsTimer = 0.0f;
        }
    }
    
    // 获取全局游戏状态
    std::shared_ptr<GameStateComponent> GetGlobalGameState() {
        auto entities = GetEntities();
        for (auto entity : entities) {
            auto gameState = ECS::GetCoordinator().GetComponent<GameStateComponent>(entity);
            if (gameState) {
                return gameState;
            }
        }
        return nullptr;
    }
    
    // 游戏控制方法
    void Pause() {
        // 触发游戏暂停事件
        ECS::GetCoordinator().GetEventManager().Emit<GamePauseEvent>(ECS::INVALID_ENTITY_ID, true);
    }
    
    void Resume() {
        // 触发游戏暂停事件
        ECS::GetCoordinator().GetEventManager().Emit<GamePauseEvent>(ECS::INVALID_ENTITY_ID, false);
    }
    
    bool IsPaused() {
        auto gameState = GetGlobalGameState();
        if (gameState) {
            return gameState->isPaused;
        }
        return false;
    }
    
    void GameOver() {
        auto gameState = GetGlobalGameState();
        if (gameState) {  
            ECS::GetCoordinator().GetEventManager().Emit<GameOverEvent>(ECS::INVALID_ENTITY_ID,gameState->score);
        }
    }
    
    void ResetGame() {
        // 清理所有游戏实体
        ECS::GetCoordinator().DestoryAllEntities();
        
        // 触发游戏重置事件
        ECS::GetCoordinator().GetEventManager().Emit<GameResetEvent>(ECS::INVALID_ENTITY_ID);
        
        // 重新创建游戏状态实体
        auto entityWeakPtr = ECS::GetCoordinator().CreateEntity();
        if (auto entityPtr = entityWeakPtr.lock()) {
            auto gameState = ECS::GetCoordinator().AddComponent<GameStateComponent>(entityPtr->GetID());
            if (gameState) {
                gameState->gameMode = GameStateComponent::GameMode::Survival;
                gameState->gameTime = 0;
                gameState->score = 0;
                gameState->difficulty = resetDifficulty;
                gameState->isPaused = false;
                gameState->isGameOver = false;
                gameState->isBossActive = false;
                
                // 初始化解锁内容
                gameState->unlockedShips["Guardian"] = true;
                gameState->unlockedWeapons["BasicLaser"] = true;
            }
        }
    }
    
    void StartGame() {
        ECS::GetCoordinator().GetEventManager().Emit<GameStartEvent>(ECS::INVALID_ENTITY_ID);
    }

    void SetUpdating() {
        auto gameState = GetGlobalGameState();
        if (gameState) {
            gameState->isUpdating = true;
        }
    }

    void EndUpdating() {
        auto gameState = GetGlobalGameState();
        if (gameState) {
            gameState->isUpdating = false;
        }
    }
    
    // FPS相关方法
    int GetFPS() const { return fps; }
    
private:
    float fpsTimer = 0.0f;
    int frameCount = 0;
    int fps = 0;
    float resetDifficulty = 1.0f;
};