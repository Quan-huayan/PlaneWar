module;

#include "macros.h"

export module StarSurvivor.Systems.Tools.EnemyUtils;

import Utils;
import StarSurvivor.Components.EnemyComponent;

// 敌人工具类
export class EnemyUtils {
public:
    // 根据敌人类型获取颜色
    static ColorF GetEnemyColor(EnemyComponent::EnemyType type) {
        switch (type) {
        case EnemyComponent::EnemyType::Scout:
            return ColorF::FromRGB(100, 200, 100);
        case EnemyComponent::EnemyType::Interceptor:
            return ColorF::FromRGB(200, 100, 100);
        case EnemyComponent::EnemyType::Turret:
            return ColorF::FromRGB(150, 150, 200);
        case EnemyComponent::EnemyType::Destroyer:
            return ColorF::FromRGB(255, 100, 0);
        case EnemyComponent::EnemyType::Carrier:
            return ColorF::FromRGB(100, 100, 255);
        case EnemyComponent::EnemyType::Jammer:
            return ColorF::FromRGB(200, 100, 200);
        default:
            return ColorF::FromRGB(200, 200, 200);
        }
    }
    
    // 根据敌人类型获取生命值
    static float GetEnemyHealth(EnemyComponent::EnemyType type) {
        switch (type) {
        case EnemyComponent::EnemyType::Scout: return 30.0f;
        case EnemyComponent::EnemyType::Interceptor: return 50.0f;
        case EnemyComponent::EnemyType::Turret: return 80.0f;
        case EnemyComponent::EnemyType::Destroyer: return 200.0f;
        case EnemyComponent::EnemyType::Carrier: return 150.0f;
        case EnemyComponent::EnemyType::Jammer: return 40.0f;
        default: return 30.0f;
        }
    }
    
    // 根据敌人类型获取伤害值
    static float GetEnemyDamage(EnemyComponent::EnemyType type) {
        switch (type) {
        case EnemyComponent::EnemyType::Scout: return 5.0f / 2;
        case EnemyComponent::EnemyType::Interceptor: return 8.0f / 2;
        case EnemyComponent::EnemyType::Turret: return 10.0f / 2;
        case EnemyComponent::EnemyType::Destroyer: return 15.0f / 2;
        case EnemyComponent::EnemyType::Carrier: return 12.0f / 2;
        case EnemyComponent::EnemyType::Jammer: return 6.0f / 2;
        default: return 5.0f;
        }
    }
    
    // 根据敌人类型获取射速
    static float GetEnemyFireRate(EnemyComponent::EnemyType type) {
        switch (type) {
        case EnemyComponent::EnemyType::Scout: return 1.0f;
        case EnemyComponent::EnemyType::Interceptor: return 1.5f;
        case EnemyComponent::EnemyType::Turret: return 2.0f;
        case EnemyComponent::EnemyType::Destroyer: return 1.5f;
        case EnemyComponent::EnemyType::Carrier: return 0.5f;
        case EnemyComponent::EnemyType::Jammer: return 1.2f;
        default: return 1.0f;
        }
    }
    
    // 根据敌人类型获取得分
    static int GetEnemyScore(EnemyComponent::EnemyType type) {
        switch (type) {
        case EnemyComponent::EnemyType::Scout: return 10;
        case EnemyComponent::EnemyType::Interceptor: return 15;
        case EnemyComponent::EnemyType::Turret: return 20;
        case EnemyComponent::EnemyType::Destroyer: return 100;
        case EnemyComponent::EnemyType::Carrier: return 75;
        case EnemyComponent::EnemyType::Jammer: return 12;
        default: return 10;
        }
    }
    
    // 从权重列表中随机获取敌人类型
    static EnemyComponent::EnemyType GetRandomEnemyType(
        const std::vector<std::pair<EnemyComponent::EnemyType, int>>& enemyWeights
    ) {
        int totalWeight = 0;
        for (const auto& weight : enemyWeights) {
            totalWeight += weight.second;
        }
        
        int randomValue = rand() % totalWeight;
        int currentWeight = 0;
        
        for (const auto& weight : enemyWeights) {
            currentWeight += weight.second;
            if (randomValue < currentWeight) {
                return weight.first;
            }
        }
        
        return EnemyComponent::EnemyType::Scout;
    }
    
    // 增加游戏难度
    static void IncreaseDifficulty(
        std::vector<std::pair<EnemyComponent::EnemyType, int>>& enemyWeights,
        float& spawnInterval,
        int& baseEnemyCount
    ) {
        // 增加敌人强度
        for (auto& weight : enemyWeights) {
            // 减少简单敌人的权重，增加困难敌人的权重
            if (weight.first == EnemyComponent::EnemyType::Scout) {
                weight.second = std::max(10, weight.second - 5);
            } else {
                weight.second = std::min(90, weight.second + 5);
            }
        }
        
        // 减少生成间隔
        spawnInterval = std::max(0.5f, spawnInterval * 0.95f);
        
        // 增加基础敌人数量
        baseEnemyCount++;
    }
};
