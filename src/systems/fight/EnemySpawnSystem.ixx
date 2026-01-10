// EnemySpawnSystem.ixx
export module StarSurvivor.Systems.EnemySpawnSystem;

import <memory>;
import <vector>;

import Utils;
import Framework;
import Framework.Scene;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Components.EnemyComponent;

// 敌人生成系统
export class EnemySpawnSystem : public ECS::System {
public:
    enum class WaveType {
        Normal,
        Elite,
        Boss,
        Special,
        Mixed
    };
    
    void Initialize() override;
    void Update(float deltaTime) override;
    void SpawnWave();
    void SpawnRandomEnemy();
    void SpawnEliteEnemy();
    void SpawnBoss();
    void IncreaseDifficulty();
    Scene* GetCurrentScene();
    std::shared_ptr<GameStateComponent> GetGameState();
    
    // 生成特定位置的敌人
    void SpawnEnemyAtPosition(EnemyComponent::EnemyType type, float x, float y);
    
    // 生成特殊波次
    void SpawnSpecialWave(WaveType waveType);
    
private:
    float waveTimer = 0;
    float spawnTimer = 0;
    int currentWave = 1;
    float spawnInterval = 15.0f;
    float bossSpawnInterval = 300.0f; // 5分钟
    float difficultyIncreaseInterval = 60.0f; // 每分钟增加难度
    
    int baseEnemyCount = 3;
    int maxEnemiesPerWave = 20;
    int maxEnemiesOnScreen = 30;
    
    float enemySpawnDelay = 0.2f; // 敌人之间的生成延迟
    
    std::vector<std::pair<EnemyComponent::EnemyType, int>> enemyWeights;
};