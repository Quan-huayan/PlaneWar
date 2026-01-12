// EnemySpawnSystem.cpp
module;

#include "pch.h"

#ifdef ENEMYSPAWN_LOG
#define ENEMYSPAWN_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define ENEMYSPAWN_LOG_TRACE(msg)
#endif

module StarSurvivor.Systems.EnemySpawnSystem;

import <string>;
import Logger;
import GameFramework;
import StarSurvivor.Events;
import StarSurvivor.Components.BossComponent;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Systems.Tools.EntityFactory;
import StarSurvivor.Systems.Tools.EnemyUtils;

// 敌人生成系统
void EnemySpawnSystem::Initialize() {
    waveTimer = 0;
    currentWave = 0;
    currentLevel = 1;
    spawnTimer = 0;
    
    // 初始化敌人类型权重
    enemyWeights = {
        {EnemyComponent::EnemyType::Scout, 40},
        {EnemyComponent::EnemyType::Interceptor, 25},
        {EnemyComponent::EnemyType::Turret, 15},
        {EnemyComponent::EnemyType::Carrier, 10},
        {EnemyComponent::EnemyType::Jammer, 10}
    };
    
    // 初始化波次生成器
    InitializeWaveGenerator();
    LoadLevelConfig(currentLevel);

    // 注册游戏启动事件
    eventManager->Subscribe<GameStartEvent>([this](ECS::EntityID entityID, std::shared_ptr<GameStartEvent> event)
    {
        LoadLevelConfig(event -> level + 1);
    });

    eventManager->Subscribe<BossDefeatedEvent>([this](ECS::EntityID entityID, std::shared_ptr<BossDefeatedEvent> event)
    {
        OnGameClear();
    });
}

void EnemySpawnSystem::Update(float deltaTime) {
    static bool first = true;
    auto gameState = GetGameState();
    if (!gameState || gameState->isPaused) return;
    
    waveTimer += deltaTime;
    spawnTimer += deltaTime;
    
    if(first)
    {
        gameState->isBossActive = false;
        first = false;
    }

    // 检查是否需要生成Boss
    if (!gameState->isBossActive && waveTimer >= bossSpawnInterval) {
        gameState->isBossActive = true;
        SpawnBoss();
        waveTimer = 0;
        return;
    }
    
    // 生成普通敌人波次
    if (spawnTimer >= spawnInterval) {
        SpawnWave();
        spawnTimer = 0;
    }
    
    // 随时间增加难度
    if (waveTimer >= difficultyIncreaseInterval) {
        IncreaseDifficulty();
        waveTimer = 0;
    }
    
    // 检查游戏是否通关
    if (CheckGameClear()) {
        OnGameClear();
    }
}

void EnemySpawnSystem::SpawnWave() {
    currentWave++;
    
    // 检查屏幕上的敌人数量
    auto enemies = ECS::GetCoordinator().GetEntitiesWithComponents<EnemyComponent>();
    if (enemies.size() >= maxEnemiesOnScreen) {
        return; // 敌人数量达到上限，跳过本次波次
    }
    
    // 使用波次配置生成敌人
    if (!currentLevelConfig.waves.empty()) {
        int waveIndex = (currentWave - 1) % currentLevelConfig.waves.size();
        SpawnWaveFromConfig(currentLevelConfig.waves[waveIndex]);
    } else {
        // 后备方案：随机生成敌人
        int enemyCount = baseEnemyCount + (currentWave * 2);
        enemyCount = std::min(enemyCount, maxEnemiesPerWave);
        
        for (int i = 0; i < enemyCount; i++) {
            float delay = i * enemySpawnDelay;
            SpawnRandomEnemy();
        }
    }
}

void EnemySpawnSystem::InitializeWaveGenerator() {
    // 加载所有预设关卡配置
    levelConfigs = WaveGenerator::GetAllPresetLevels();
}

void EnemySpawnSystem::LoadLevelConfig(int level) {
    if (levelConfigs.find(level) != levelConfigs.end()) {
        currentLevelConfig = levelConfigs[level];
        currentLevel = level;
    } else {
        // 加载默认关卡配置
        currentLevelConfig = WaveGenerator::GetPresetLevel(1);
        currentLevel = 1;
    }
}

void EnemySpawnSystem::SpawnWaveFromConfig(const WaveConfig& waveConfig) {
    auto scene = GetCurrentScene();
    if (!scene) return;
    
    // 生成普通敌人
    float spawnX = 0, spawnY = 0;
    int side = rand() % 4;
    
    switch (side) {
    case 0: // 上边
        spawnX = rand() % WINDOW_WIDTH;
        spawnY = 50;
        break;
    case 1: // 右边
        spawnX = WINDOW_WIDTH - 50;
        spawnY = rand() % WINDOW_HEIGHT;
        break;
    case 2: // 下边
        spawnX = rand() % WINDOW_WIDTH;
        spawnY = WINDOW_HEIGHT - 50;
        break;
    case 3: // 左边
        spawnX = 50;
        spawnY = rand() % WINDOW_HEIGHT;
        break;
    }
    
    for (const auto& enemy : waveConfig.enemies) {
        SpawnEnemyAtPosition(enemy.first, spawnX, spawnY);
        
        // 随机生成下一个敌人的位置
        side = rand() % 4;
        switch (side) {
        case 0: // 上边
            spawnX = rand() % WINDOW_WIDTH;
            spawnY = 50;
            break;
        case 1: // 右边
            spawnX = WINDOW_WIDTH - 50;
            spawnY = rand() % WINDOW_HEIGHT;
            break;
        case 2: // 下边
            spawnX = rand() % WINDOW_WIDTH;
            spawnY = WINDOW_HEIGHT - 50;
            break;
        case 3: // 左边
            spawnX = 50;
            spawnY = rand() % WINDOW_HEIGHT;
            break;
        }
    }
    
    // 生成精英敌人
    if (waveConfig.hasElite) {
        SpawnEliteEnemy();
    }
    
    // 生成Boss
    if (waveConfig.hasBoss) {
        SpawnBoss();
    }
}

void EnemySpawnSystem::SpawnEnemyAtPosition(EnemyComponent::EnemyType type, float x, float y) {
    auto scene = GetCurrentScene();
    if (!scene) return;
    
    // 创建敌人
    auto enemy = EntityFactory::CreateEnemy(
        scene,
        "Enemy",
        32,
        32,
        x,
        y,
        type,
        EnemyUtils::GetEnemyHealth(type),
        EnemyUtils::GetEnemyDamage(type),
        EnemyUtils::GetEnemyFireRate(type),
        EnemyUtils::GetEnemyScore(type)
    );
    
    if (enemy) {
        ENEMYSPAWN_LOG_TRACE("A Enemy Spawned at position. Type:" + std::to_string(static_cast<int>(type)));
    }
}

void EnemySpawnSystem::SpawnSpecialWave(WaveType waveType) {
    switch (waveType) {
    case WaveType::Elite:
        // 生成多个精英敌人
        for (int i = 0; i < 3; i++) {
            float x = 100 + (i * 200);
            float y = 100;
            SpawnEnemyAtPosition(EnemyComponent::EnemyType::Destroyer, x, y);
        }
        break;
    case WaveType::Mixed:
        // 生成混合敌人波次
        SpawnEnemyAtPosition(EnemyComponent::EnemyType::Carrier, 200, 100);
        SpawnEnemyAtPosition(EnemyComponent::EnemyType::Jammer, 400, 100);
        SpawnEnemyAtPosition(EnemyComponent::EnemyType::Interceptor, 600, 100);
        break;
    case WaveType::Special:
        // 生成特殊敌人波次（例如：多个Jammer）
        for (int i = 0; i < 4; i++) {
            float x = 150 + (i * 150);
            float y = 100;
            SpawnEnemyAtPosition(EnemyComponent::EnemyType::Jammer, x, y);
        }
        break;
    default:
        break;
    }
}

void EnemySpawnSystem::SpawnRandomEnemy() {
    auto scene = GetCurrentScene();
    if (!scene) return;
    
    // 根据权重随机选择敌人类型
    EnemyComponent::EnemyType enemyType = EnemyUtils::GetRandomEnemyType(enemyWeights);
    
    // 生成位置（屏幕边缘）
    float spawnX = 0, spawnY = 0;
    int side = rand() % 4;
    
    switch (side) {
    case 0: // 上边
        spawnX = rand() % WINDOW_WIDTH;
        spawnY = 50;
        break;
    case 1: // 右边
        spawnX = WINDOW_WIDTH - 50;
        spawnY = rand() % WINDOW_HEIGHT;
        break;
    case 2: // 下边
        spawnX = rand() % WINDOW_WIDTH;
        spawnY = WINDOW_HEIGHT - 50;
        break;
    case 3: // 左边
        spawnX = 50;
        spawnY = rand() % WINDOW_HEIGHT;
        break;
    }
    
    // 创建敌人
    auto enemy = EntityFactory::CreateEnemy(
        scene,
        "Enemy",
        32,
        32,
        spawnX,
        spawnY,
        enemyType,
        EnemyUtils::GetEnemyHealth(enemyType),
        EnemyUtils::GetEnemyDamage(enemyType),
        EnemyUtils::GetEnemyFireRate(enemyType),
        EnemyUtils::GetEnemyScore(enemyType)
    );
    
    if (enemy) {
        ENEMYSPAWN_LOG_TRACE("A Enemy Spawned. Type:" + std::to_string(static_cast<int>(enemyType)));
    }
}

void EnemySpawnSystem::SpawnEliteEnemy() {
    auto scene = GetCurrentScene();
    if (!scene) return;
    
    // 创建精英敌人
    auto enemy = EntityFactory::CreateEliteEnemy(scene, 400, 100);

    ENEMYSPAWN_LOG_TRACE("A Elite Enemy Spawned.");
    
    if (enemy) {
        // 获取敌人组件并设置移动速度
        auto enemyComp = ECS::GetCoordinator().GetComponent<EnemyComponent>(enemy);
        if (enemyComp) {
            enemyComp->moveSpeed = 150.0f;
        }
    }
}

void EnemySpawnSystem::SpawnBoss() {
    auto scene = GetCurrentScene();
    if (!scene) return;
    
    // 创建Boss
    auto boss = EntityFactory::CreateBoss(scene, 400, 150);
    
    if (boss) {
        // 添加Boss组件
        auto bossComp = boss.AddScriptComponent<BossComponent>();
        if (bossComp) {
            bossComp->enemyType = EnemyComponent::EnemyType::Destroyer;
            //bossComp->scoreValue = 1000 * currentLevel;
            
            // 获取当前关卡的Boss行为字符串
            std::string behaviorString = GetBossBehaviorStringForLevel(currentLevel);
            bossComp->SetBehaviorString(behaviorString);
        }
        
        // 设置游戏状态
        auto gameState = GetGameState();
        if (gameState) {
            gameState->isBossActive = true;
        }
    }
}

void EnemySpawnSystem::IncreaseDifficulty() {
    EnemyUtils::IncreaseDifficulty(enemyWeights, spawnInterval, baseEnemyCount);
}

Scene* EnemySpawnSystem::GetCurrentScene() {
    return GetGameFramework().GetCurrentScene();
}

std::shared_ptr<GameStateComponent> EnemySpawnSystem::GetGameState() {
    return std::move(ECS::GetCoordinator().GetSystemManager().GetSystem<GameManagerSystem>()->GetGlobalGameState());
}

int EnemySpawnSystem::GetCurrentLevel() const {
    return currentLevel;
}

void EnemySpawnSystem::SetCurrentLevel(int level) {
    currentLevel = level;
}

std::string EnemySpawnSystem::GetBossBehaviorStringForLevel(int level) {
    switch (level) {
    case 1:
        // 第一关Boss：基础属性，简单攻击模式
        return "moveSpeed:100.0;attackRate:1.0;health:5.0;damage:1.5;phases:Phase1,Phase2;abilities:SpecialAttack,DoubleAttack;";
    case 2:
        // 第二关Boss：速度更快，攻击更频繁
        return "moveSpeed:120.0;attackRate:1.2;health:8.0;damage:2.0;phases:Phase1,Phase2,Phase3;abilities:SpecialAttack,DoubleAttack,RapidFire;";
    case 3:
        // 第三关Boss：高生命值，高伤害，快速攻击
        return "moveSpeed:140.0;attackRate:1.5;health:12.0;damage:2.5;phases:Phase1,Phase2,Phase3;abilities:SpecialAttack,DoubleAttack,RapidFire,UltimateAttack;";
    default:
        // 默认Boss行为
        return "moveSpeed:100.0;attackRate:1.0;health:5.0;damage:1.5;phases:Phase1,Phase2;abilities:SpecialAttack;";
    }
}

bool EnemySpawnSystem::CheckGameClear() {
    auto gameState = GetGameState();
    if (!gameState) return false;
    
    // 检查是否满足通关条件：击败当前关卡的Boss
    // 这里假设当Boss被击败且当前是最后一波时，游戏通关
    /*if (currentLevel >= 3 && !gameState->isBossActive) {
        // 检查是否所有敌人都已被清除
        auto enemies = ECS::GetCoordinator().GetEntitiesWithComponents<EnemyComponent>();
        if (enemies.empty()) {
            return true;
        }
    }*/
    
    return false;
}

void EnemySpawnSystem::OnGameClear() {
    auto gameState = GetGameState();
    if (!gameState) return;
    
    LOG_INFO("游戏通关！当前关卡: " + std::to_string(currentLevel));
    
    // 发出游戏通关事件
    ECS::GetCoordinator().GetEventManager().Emit<GameClearEvent>(0, currentLevel);
    
    // 设置游戏状态为通关
    gameState->isGameOver = true;
    gameState->isGameClear = true;
}