// WaveGenerator.ixx
// 波次生成工具类，用于从预设字符串生成敌人波次
module;

#include "pch.h"

export module StarSurvivor.Systems.Tools.WaveGenerator;

import <string>;
import <vector>;
import <map>;
import <sstream>;
import <algorithm>;
import Logger;
import StarSurvivor.Components.EnemyComponent;

// 波次配置结构
export struct WaveConfig {
    int enemyCount;
    std::vector<std::pair<EnemyComponent::EnemyType, float>> enemies;
    float spawnDelay;
    bool hasElite;
    bool hasBoss;
};

// 关卡配置结构
export struct LevelConfig {
    std::string name;
    std::vector<WaveConfig> waves;
    float bossSpawnTime;
};

// 波次生成工具类
export class WaveGenerator {
public:
    // 从字符串解析波次配置
    static WaveConfig ParseWaveString(std::istringstream& ss) {
        WaveConfig config;
        config.enemyCount = 0;
        config.spawnDelay = 0.2f;
        config.hasElite = false;
        config.hasBoss = false;

        std::string token;
        
        try{
            while (ss >> token) {
                if (token.starts_with("|"))
                {
                    break;
                } else if (token.starts_with("count:")) {
                    config.enemyCount = std::stoi(token.substr(6));
                } else if (token.starts_with("delay:")) {
                    config.spawnDelay = std::stof(token.substr(6));
                } else if (token.starts_with("elite")) {
                    config.hasElite = true;
                } else if (token.starts_with("boss")) {
                    config.hasBoss = true;
                } else {
                    // 解析敌人类型和数量
                    size_t colonPos = token.find(':');
                    if (colonPos != std::string::npos) {
                        std::string typeStr = token.substr(0, colonPos);
                        int count = std::stoi(token.substr(colonPos + 1));
                        
                        EnemyComponent::EnemyType type = StringToEnemyType(typeStr);
                        if (type != EnemyComponent::EnemyType::Scout) {
                            for (int i = 0; i < count; i++) {
                                config.enemies.push_back({type, 1.0f});
                            }
                            config.enemyCount += count;
                        }
                    }
                }
            }
        } catch (std::exception& e) {
            LOG_ERROR_FMT("Error in Create: %s", e.what());
        }
        
        return config;
    }
    
    // 从字符串解析关卡配置
    static LevelConfig ParseLevelString(const std::string& levelString) {
        LevelConfig config;
        
        std::istringstream ss(levelString);
        std::string token;
        
        while (ss >> token) {
            if (token.starts_with("name:")) {
                config.name = token.substr(5);
            } else if (token.starts_with("bossTime:")) {
                config.bossSpawnTime = std::stof(token.substr(9));
            } else if (token.starts_with("wave:")) {
                std::string waveStr = token.substr(5);
                config.waves.push_back(ParseWaveString(ss));
            }
        }
        
        return config;
    }
    
    // 获取预设关卡配置
    static LevelConfig GetPresetLevel(int levelNumber) {
        switch (levelNumber) {
        case 1:
            return ParseLevelString("name:Level1 bossTime:120 wave: count:5 scout:3 interceptor:2 delay:0.3 | wave: count:8 scout:4 interceptor:3 turret:1 delay:0.25 | wave:count:10 scout:5 interceptor:3 turret:2 delay:0.2");
        case 2:
            return ParseLevelString("name:Level2 bossTime:180 wave: count:8 scout:4 interceptor:3 turret:1 delay:0.25 | wave:count:12 scout:5 interceptor:4 turret:2 carrier:1 delay:0.2 | wave:count:15 scout:6 interceptor:5 turret:2 carrier:2 delay:0.15 elite");
        case 3:
            return ParseLevelString("name:Level3 bossTime:240 wave: count:12 scout:5 interceptor:4 turret:2 carrier:1 delay:0.2 | wave:count:18 scout:6 interceptor:6 turret:3 carrier:2 jammer:1 delay:0.15 | wave:count:20 scout:7 interceptor:7 turret:3 carrier:2 jammer:1 delay:0.1 boss");
        default:
            return ParseLevelString("name:Default bossTime:120 wave: count:5 scout:3 interceptor:2 delay:0.3");
        }
    }
    
    // 获取所有预设关卡
    static std::map<int, LevelConfig> GetAllPresetLevels() {
        std::map<int, LevelConfig> levels;
        for (int i = 1; i <= 3; i++) {
            levels[i] = GetPresetLevel(i);
        }
        return levels;
    }
    
private:
    // 将字符串转换为敌人类型
    static EnemyComponent::EnemyType StringToEnemyType(const std::string& typeStr) {
        if (typeStr == "scout") return EnemyComponent::EnemyType::Scout;
        if (typeStr == "interceptor") return EnemyComponent::EnemyType::Interceptor;
        if (typeStr == "turret") return EnemyComponent::EnemyType::Turret;
        if (typeStr == "carrier") return EnemyComponent::EnemyType::Carrier;
        if (typeStr == "jammer") return EnemyComponent::EnemyType::Jammer;
        if (typeStr == "destroyer") return EnemyComponent::EnemyType::Destroyer;
        return EnemyComponent::EnemyType::Scout;
    }
};