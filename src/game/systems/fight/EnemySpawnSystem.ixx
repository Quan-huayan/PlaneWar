// EnemySpawnSystem.ixx
export module StarSurvivor.Systems.EnemySpawnSystem;

import std;

import Utils;
import Framework;
import GameFramework.Scene;
import GameFramework.Components.GameStateComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Game.SceneContent;

// 波次配置结构（原 WaveGenerator，随数据化迁入）
export struct WaveConfig {
    int enemyCount;
    std::vector<std::pair<EnemyComponent::EnemyType, float>> enemies;
    float spawnDelay;
    bool hasElite;
    bool hasBoss;
    int bossCount = 0; // 本波 Boss 数量（一次生成多个，如 Level3 同时两个 Boss）
};

// 关卡配置结构
export struct LevelConfig {
    std::string name;
    std::vector<WaveConfig> waves;
    float bossSpawnTime;
};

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
    
    
    void SpawnWaveFromConfig(const WaveConfig& waveConfig);
    void LoadLevelConfig(int level);
    
    // 游戏通关判定
    bool CheckGameClear();
    void OnGameClear();
    
private:
    // 难度爬升参数（原 EnemyUtils::IncreaseDifficulty，随拆分迁入）
    static constexpr int DifficultyWeightStep = 5;    // 每次难度升级 ±5 权重
    static constexpr int MinWeight = 10;              // Scout 权重下限
    static constexpr int MaxWeight = 90;              // 其他敌人权重上限
    static constexpr float SpawnIntervalDecay = 0.95f; // 生成间隔衰减率
    static constexpr float MinSpawnInterval = 0.5f;   // 生成间隔下限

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

    // 根据权重随机选择敌人类型（权重来自 GameScene.json spawn.weights）
    EnemyComponent::EnemyType SelectRandomEnemyType();
    
    // 波次生成相关
    std::map<int, LevelConfig> levelConfigs;
    LevelConfig currentLevelConfig;

    // 本关 Boss 总数（LoadLevelConfig 统计 hasBoss 波数；通关 = 击败全部 Boss）
    int bossCount = 0;
};