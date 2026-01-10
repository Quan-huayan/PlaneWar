// EnemySpawnSystem.cpp
module;

#include "../../pch.h"

#ifdef ENEMYSPAWN_LOG
#define ENEMYSPAWN_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define ENEMYSPAWN_LOG_TRACE(msg)
#endif

module StarSurvivor.Systems.EnemySpawnSystem;

import <string>;
import Logger;
import GameFramework;
import StarSurvivor.Components.BossComponent;
import StarSurvivor.Components.SpriteComponent;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Systems.Tools.EntityFactory;
import StarSurvivor.Systems.Tools.EnemyUtils;

// 敌人生成系统
void EnemySpawnSystem::Initialize() {
    waveTimer = 0;
    currentWave = 0;
    spawnTimer = 0;
    
    // 初始化敌人类型权重
    enemyWeights = {
        {EnemyComponent::EnemyType::Scout, 40},
        {EnemyComponent::EnemyType::Interceptor, 25},
        {EnemyComponent::EnemyType::Turret, 15},
        {EnemyComponent::EnemyType::Carrier, 10},
        {EnemyComponent::EnemyType::Jammer, 10}
    };
}

void EnemySpawnSystem::Update(float deltaTime) {
    auto gameState = GetGameState();
    if (!gameState || gameState->isPaused) return;
    
    waveTimer += deltaTime;
    spawnTimer += deltaTime;
    
    // 检查是否需要生成Boss
    if (!gameState->isBossActive && waveTimer >= bossSpawnInterval) {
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
}

void EnemySpawnSystem::SpawnWave() {
    currentWave++;
    
    // 根据波次决定敌人数量
    int enemyCount = baseEnemyCount + (currentWave * 2);
    enemyCount = std::min(enemyCount, maxEnemiesPerWave);
    
    // 检查屏幕上的敌人数量
    auto enemies = ECS::GetCoordinator().GetEntitiesWithComponents<EnemyComponent>();
    if (enemies.size() >= maxEnemiesOnScreen) {
        return; // 敌人数量达到上限，跳过本次波次
    }
    
    // 生成敌人，考虑延迟
    for (int i = 0; i < enemyCount; i++) {
        // 简单的延迟机制，通过i控制
        float delay = i * enemySpawnDelay;
        // 这里可以使用定时器或协程实现更精确的延迟
        SpawnRandomEnemy();
    }
    
    // 每5波生成一个精英
    if (currentWave % 5 == 0) {
        SpawnEliteEnemy();
    }
    
    // 每10波生成一个特殊波次
    if (currentWave % 10 == 0) {
        SpawnSpecialWave(WaveType::Mixed);
    }
}

void EnemySpawnSystem::SpawnEnemyAtPosition(EnemyComponent::EnemyType type, float x, float y) {
    auto scene = GetCurrentScene();
    if (!scene) return;
    
    // 创建敌人
    auto enemy = EntityFactory::CreateEnemy(
        scene,
        "Enemy",
        EnemyUtils::GetEnemyColor(type),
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
        EnemyUtils::GetEnemyColor(enemyType),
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
            bossComp->scoreValue = 1000;
            bossComp->moveSpeed = 100.0f;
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