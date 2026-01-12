// EnemySpawnSystem.ixx
export module StarSurvivor.Systems.EnemySpawnSystem;

import <memory>;
import <vector>;
import <map>;

import Utils;
import Framework;
import Framework.Scene;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Systems.Tools.WaveGenerator;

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
    
    // 关卡相关方法
    int GetCurrentLevel() const;
    void SetCurrentLevel(int level);
    
    // 获取Boss行为字符串
    std::string GetBossBehaviorStringForLevel(int level);
    
    // 波次生成相关方法
    void InitializeWaveGenerator();
    void SpawnWaveFromConfig(const WaveConfig& waveConfig);
    void LoadLevelConfig(int level);
    
    // 游戏通关判定
    bool CheckGameClear();
    void OnGameClear();
    
private:
    float waveTimer = 0;
    float spawnTimer = 0;
    int currentWave = 1;
    int currentLevel = 1;
    float spawnInterval = 8.0f; // 8syibo
    float bossSpawnInterval = 14.0f; // 1分钟
    float difficultyIncreaseInterval = 300.0f; // 每分钟增加难度
    
    int baseEnemyCount = 3;
    int maxEnemiesPerWave = 20;
    int maxEnemiesOnScreen = 30;
    
    float enemySpawnDelay = 0.2f; // 敌人之间的生成延迟
    
    std::vector<std::pair<EnemyComponent::EnemyType, int>> enemyWeights;
    
    // 波次生成相关
    std::map<int, LevelConfig> levelConfigs;
    LevelConfig currentLevelConfig;
};