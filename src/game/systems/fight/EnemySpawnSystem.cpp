// EnemySpawnSystem.cpp
module;


#ifdef ENEMYSPAWN_LOG
#define ENEMYSPAWN_LogTrace(msg) LogTrace(msg)
#else
#define ENEMYSPAWN_LogTrace(msg)
#endif

module StarSurvivor.Systems.EnemySpawnSystem;
import Framework.Platform;

import std;

import Logger;
import GameFramework;
import GameFramework.Screen;
import StarSurvivor.Events;
import StarSurvivor.Components.BossComponent;
import GameFramework.Components.SpriteComponent;
import StarSurvivor.Systems.GameManagerSystem;
import StarSurvivor.Game.SceneContent;
import StarSurvivor.Systems.Tools.PrefabFactory;
import StarSurvivor.Components.BossComponent;
import StarSurvivor.Balance;

// 敌人生成系统
void EnemySpawnSystem::Initialize() {
    waveTimer = 0;
    currentWave = 0;
    currentLevel = 1;
    spawnTimer = 0;
    
    // 敌人权重/生成参数来自场景内容（SceneContent：config/scenes/GameScene.json）
    auto& spawn = SceneContent::GetInstance().GetSpawn("GameScene");
    enemyWeights.clear();
    spawn.Get("weights").ForEachObject([&](const std::string& key, const Json::JsonValue& v) {
        enemyWeights.push_back({EnemyComponent::StringToEnemyType(key), (int)v.AsNumber()});
    });
    if (spawn.Get("spawnInterval").IsNumber()) spawnInterval = (float)spawn.Get("spawnInterval").AsNumber();
    if (spawn.Get("boss").Get("interval").IsNumber()) bossSpawnInterval = (float)spawn.Get("boss").Get("interval").AsNumber();

    LoadLevelConfig(currentLevel);

    // 重新开始时重置生成进度：第一局残留的 waveTimer/spawnTimer 会让第二局开局
    // 立即触发 Boss/波次生成（玩家措手不及"横死"），必须随 GameResetEvent 清零
    eventManager->Subscribe<GameResetEvent>([this](ECS::EntityID, std::shared_ptr<GameResetEvent>) {
        waveTimer = 0;
        spawnTimer = 0;
        currentWave = 0;
    });

    // 注册游戏启动事件
    eventManager->Subscribe<GameStartEvent>([this](ECS::EntityID entityID, std::shared_ptr<GameStartEvent> event)
    {
        LoadLevelConfig(event -> level + 1);
    });

    eventManager->Subscribe<BossDefeatedEvent>([this](ECS::EntityID entityID, std::shared_ptr<BossDefeatedEvent> event)
    {
        auto gameState = GetGameState();
        if (!gameState) return;

        // 重算"场上是否还有存活 Boss"（DeferDestroy 已清签名，查询只含存活 Boss；支持同时多个）
        auto bosses = ECS::GetCoordinator().GetEntitiesWithComponents<BossComponent>();
        gameState->isBossActive = !bosses.empty();

        // 关底关卡：全部 Boss 击败才通关（Level3 两个 Boss 需全部击杀；避免"杀一个就结束"）；
        // 生存关卡（bossCount == 0）：Boss 是精英怪，击败不触发通关
        if (bossCount > 0 && gameState->bossesDefeated >= bossCount) {
            OnGameClear();
        }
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

    // 检查是否需要生成Boss（bossCount == 0 的生存关卡：按间隔无限生成；
    // bossCount > 0 的关卡：Boss 全部击败后不再生成）
    if (!gameState->isBossActive && waveTimer >= bossSpawnInterval &&
        (bossCount == 0 || gameState->bossesDefeated < bossCount)) {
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

void EnemySpawnSystem::LoadLevelConfig(int level) {
    // 波次配置来自场景内容（SceneContent：config/scenes/GameScene.json 的 levels[level-1]）
    auto& spawn = SceneContent::GetInstance().GetSpawn("GameScene");
    auto& levelJson = spawn.Get("levels").Get((size_t)(level - 1));
    if (levelJson.IsNull()) {
        currentLevelConfig = LevelConfig{};
        currentLevel = 1;
        return;
    }
    LevelConfig config;
    config.name = "Level" + std::to_string(level);
    auto& waves = levelJson.Get("waves");
    for (size_t i = 0; i < waves.Size(); ++i) {
        WaveConfig wave;
        wave.enemyCount = 0;
        wave.spawnDelay = (float)waves.Get(i).Get("delay").AsNumber();
        wave.hasElite = waves.Get(i).Get("elite").AsBool();
        // boss 字段支持布尔（true → 1 个）与数字（N → 同时生成 N 个）
        auto& bossJson = waves.Get(i).Get("boss");
        wave.hasBoss = (bossJson.IsBool() && bossJson.AsBool()) ||
                       (bossJson.IsNumber() && bossJson.AsNumber() > 0);
        wave.bossCount = bossJson.IsNumber() ? (int)bossJson.AsNumber() : (wave.hasBoss ? 1 : 0);
        waves.Get(i).Get("enemies").ForEachObject([&](const std::string& key, const Json::JsonValue& v) {
            int count = (int)v.AsNumber();
            auto type = EnemyComponent::StringToEnemyType(key);
            for (int j = 0; j < count; ++j) wave.enemies.push_back({type, 1.0f});
            wave.enemyCount += count;
        });
        config.waves.push_back(std::move(wave));
    }
    currentLevelConfig = std::move(config);
    currentLevel = level;

    // 统计本关 Boss 总数（各波 bossCount 之和；通关判定 = bossesDefeated >= bossCount）
    bossCount = 0;
    for (const auto& w : currentLevelConfig.waves) {
        bossCount += w.bossCount;
    }
}

void EnemySpawnSystem::SpawnWaveFromConfig(const WaveConfig& waveConfig) {
    auto scene = GetCurrentScene();
    if (!scene) return;
    auto gameState = GetGameState();
    if (!gameState) return;

    // 生成普通敌人（刷怪范围随运行时屏幕尺寸）
    const auto screenSize = Screen::GetScreenSize();
    float spawnX = 0, spawnY = 0;
    int side = std::rand() % 4;

    switch (side) {
    case 0: // 上边
        spawnX = static_cast<float>(std::rand() % static_cast<int>(screenSize.width));
        spawnY = EnemySpawnMargin;
        break;
    case 1: // 右边
        spawnX = screenSize.width - EnemySpawnMargin;
        spawnY = static_cast<float>(std::rand() % static_cast<int>(screenSize.height));
        break;
    case 2: // 下边
        spawnX = static_cast<float>(std::rand() % static_cast<int>(screenSize.width));
        spawnY = screenSize.height - EnemySpawnMargin;
        break;
    case 3: // 左边
        spawnX = EnemySpawnMargin;
        spawnY = static_cast<float>(std::rand() % static_cast<int>(screenSize.height));
        break;
    }

    for (const auto& enemy : waveConfig.enemies) {
        SpawnEnemyAtPosition(enemy.first, spawnX, spawnY);

        // 随机生成下一个敌人的位置
        side = std::rand() % 4;
        switch (side) {
        case 0: // 上边
            spawnX = static_cast<float>(std::rand() % static_cast<int>(screenSize.width));
            spawnY = EnemySpawnMargin;
            break;
        case 1: // 右边
            spawnX = screenSize.width - EnemySpawnMargin;
            spawnY = static_cast<float>(std::rand() % static_cast<int>(screenSize.height));
            break;
        case 2: // 下边
            spawnX = static_cast<float>(std::rand() % static_cast<int>(screenSize.width));
            spawnY = screenSize.height - EnemySpawnMargin;
            break;
        case 3: // 左边
            spawnX = EnemySpawnMargin;
            spawnY = static_cast<float>(std::rand() % static_cast<int>(screenSize.height));
            break;
        }
    }
    
    // 生成精英敌人
    if (waveConfig.hasElite) {
        SpawnEliteEnemy();
    }
    
    // 生成Boss（按本波配置数量一次生成，如 Level3 同时两个 Boss；
    // Boss 在场或已击败全部时不再重复生成——wave 循环到 boss 波不会累积）
    if (waveConfig.hasBoss && !gameState->isBossActive && gameState->bossesDefeated < bossCount) {
        for (int i = 0; i < waveConfig.bossCount; ++i) {
            SpawnBoss();
        }
    }
}

void EnemySpawnSystem::SpawnEnemyAtPosition(EnemyComponent::EnemyType type, float x, float y) {
    auto scene = GetCurrentScene();
    if (!scene) return;

    // 从 Prefab 数据装配（外观/数值全部数据驱动）
    auto enemy = PrefabFactory::Instantiate(scene, std::string("Enemy_") + EnemyComponent::EnemyTypeToString(type), x, y);

    if (enemy) {
        ENEMYSPAWN_LogTrace("A Enemy Spawned at position. Type:" + std::to_string(static_cast<int>(type)));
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
    EnemyComponent::EnemyType enemyType = SelectRandomEnemyType();
    
    // 生成位置（屏幕边缘，范围随运行时屏幕尺寸）
    const auto screenSize = Screen::GetScreenSize();
    float spawnX = 0, spawnY = 0;
    int side = std::rand() % 4;

    switch (side) {
    case 0: // 上边
        spawnX = static_cast<float>(std::rand() % static_cast<int>(screenSize.width));
        spawnY = EnemySpawnMargin;
        break;
    case 1: // 右边
        spawnX = screenSize.width - EnemySpawnMargin;
        spawnY = static_cast<float>(std::rand() % static_cast<int>(screenSize.height));
        break;
    case 2: // 下边
        spawnX = static_cast<float>(std::rand() % static_cast<int>(screenSize.width));
        spawnY = screenSize.height - EnemySpawnMargin;
        break;
    case 3: // 左边
        spawnX = EnemySpawnMargin;
        spawnY = static_cast<float>(std::rand() % static_cast<int>(screenSize.height));
        break;
    }
    
    // 从 Prefab 数据装配（外观/数值全部数据驱动）
    auto enemy = PrefabFactory::Instantiate(scene, std::string("Enemy_") + EnemyComponent::EnemyTypeToString(enemyType), spawnX, spawnY);
    
    if (enemy) {
        ENEMYSPAWN_LogTrace("A Enemy Spawned. Type:" + std::to_string(static_cast<int>(enemyType)));
    }
}

void EnemySpawnSystem::SpawnEliteEnemy() {
    auto scene = GetCurrentScene();
    if (!scene) return;
    
    // 从 Prefab 数据装配（数值已随 EnemyScript 组件）
    auto enemy = PrefabFactory::Instantiate(scene, "Enemy_Elite", 400, 100);

    ENEMYSPAWN_LogTrace("A Elite Enemy Spawned.");
}

void EnemySpawnSystem::SpawnBoss() {
    auto scene = GetCurrentScene();
    if (!scene) return;
    
    // Boss 外观/数值来自 Prefab；行为串来自场景内容（当前关卡）
    auto& spawn = SceneContent::GetInstance().GetSpawn("GameScene");
    std::string prefabName = "Boss_Level1";
    if (spawn.Get("boss").Get("prefab").IsString()) prefabName = spawn.Get("boss").Get("prefab").AsString();
    auto boss = PrefabFactory::Instantiate(scene, prefabName, 400, 150);

    if (boss) {
        // 添加Boss组件
        auto bossComp = boss.AddScriptComponent<BossComponent>();
        if (bossComp) {
            bossComp->enemyType = EnemyComponent::EnemyType::Destroyer;
            // 当前关卡 Boss 行为串（levels[level-1].boss.behavior；缺省回退全局 boss.behavior）
            auto& levelJson = spawn.Get("levels").Get((size_t)(currentLevel - 1));
            std::string behaviorString;
            if (levelJson.Get("boss").Get("behavior").IsString()) behaviorString = levelJson.Get("boss").Get("behavior").AsString();
            if (behaviorString.empty() && spawn.Get("boss").Get("behavior").IsString()) behaviorString = spawn.Get("boss").Get("behavior").AsString();
            if (!behaviorString.empty()) bossComp->SetBehaviorString(behaviorString);
        }
        
        // 设置游戏状态
        auto gameState = GetGameState();
        if (gameState) {
            gameState->isBossActive = true;
        }
    }
}

void EnemySpawnSystem::IncreaseDifficulty() {
    // 增加敌人强度：减少简单敌人的权重，增加困难敌人的权重
    for (auto& weight : enemyWeights) {
        if (weight.first == EnemyComponent::EnemyType::Scout) {
            weight.second = std::max(MinWeight, weight.second - DifficultyWeightStep);
        } else {
            weight.second = std::min(MaxWeight, weight.second + DifficultyWeightStep);
        }
    }

    // 减少生成间隔
    spawnInterval = std::max(MinSpawnInterval, spawnInterval * SpawnIntervalDecay);

    // 增加基础敌人数量
    baseEnemyCount++;
}

// 根据权重随机选择敌人类型（权重来自 GameScene.json spawn.weights；原 EnemyUtils::GetRandomEnemyType）
EnemyComponent::EnemyType EnemySpawnSystem::SelectRandomEnemyType() {
    int totalWeight = 0;
    for (const auto& weight : enemyWeights) {
        totalWeight += weight.second;
    }

    // JSON 缺 spawn.weights 或权重全 0 时防御（原实现 rand() % 0 会崩溃）
    if (enemyWeights.empty() || totalWeight <= 0) {
        ENEMYSPAWN_LogTrace("EnemySpawnSystem: 敌人权重为空，回退 Scout");
        return EnemyComponent::EnemyType::Scout;
    }

    int randomValue = std::rand() % totalWeight;
    int currentWeight = 0;

    for (const auto& weight : enemyWeights) {
        currentWeight += weight.second;
        if (randomValue < currentWeight) {
            return weight.first;
        }
    }

    return EnemyComponent::EnemyType::Scout;
}

Scene* EnemySpawnSystem::GetCurrentScene() {
    return GetGameApplication().GetCurrentScene();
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
    
    LogInfo("游戏通关！当前关卡: " + std::to_string(currentLevel));
    
    // 发出游戏通关事件
    ECS::GetCoordinator().GetEventManager().Emit<GameClearEvent>(0, currentLevel);
    
    // 设置游戏状态为通关
    gameState->isGameOver = true;
    gameState->isGameClear = true;
}