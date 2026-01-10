export module StarSurvivor.Systems.GameManagerSystem;

import <memory>;
import Framework;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Events;

// 游戏管理器系统
export class GameManagerSystem : public ECS::System {
public:
    void Initialize() override {
        RequireComponent<GameStateComponent>();
        fpsTimer = 0.0f;
        frameCount = 0;
        fps = 0;
    }
    
    void Update(float deltaTime) override {
        // 更新所有游戏状态组件
        auto entities = GetEntities();
        for (auto entity : entities) {
            auto gameState = ECS::GetCoordinator().GetComponent<GameStateComponent>(entity);
            if (gameState && !gameState->isPaused) {
                gameState->gameTime += deltaTime;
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
        auto gameState = GetGlobalGameState();
        if (gameState) {
            gameState->isPaused = true;
            // 触发游戏暂停事件
            ECS::GetCoordinator().GetEventManager().Emit<GamePauseEvent>(ECS::INVALID_ENTITY_ID, true);
        }
    }
    
    void Resume() {
        auto gameState = GetGlobalGameState();
        if (gameState) {
            gameState->isPaused = false;
            // 触发游戏暂停事件
            ECS::GetCoordinator().GetEventManager().Emit<GamePauseEvent>(ECS::INVALID_ENTITY_ID, false);
        }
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
            gameState->isGameOver = true;
            gameState->isPaused = true;
            // 触发游戏结束事件
            ECS::GetCoordinator().GetEventManager().Emit<GameOverEvent>(ECS::INVALID_ENTITY_ID, gameState->score);
        }
    }
    
    void ResetGame() {
        auto gameState = GetGlobalGameState();
        if (gameState) {
            gameState->gameTime = 0;
            gameState->score = 0;
            gameState->enemiesKilled = 0;
            gameState->bossesDefeated = 0;
            gameState->difficulty = 1.0f;
            gameState->isPaused = false;
            gameState->isGameOver = false;
            gameState->isBossActive = false;
            // 触发游戏重置事件
            ECS::GetCoordinator().GetEventManager().Emit<GameResetEvent>(ECS::INVALID_ENTITY_ID);
        }
    }
    
    void StartGame() {
        auto gameState = GetGlobalGameState();
        if (gameState) {
            ResetGame();
            // 触发游戏开始事件
            ECS::GetCoordinator().GetEventManager().Emit<GameStartEvent>(ECS::INVALID_ENTITY_ID);
        }
    }
    
    // FPS相关方法
    int GetFPS() const { return fps; }
    
private:
    float fpsTimer = 0.0f;
    int frameCount = 0;
    int fps = 0;
};