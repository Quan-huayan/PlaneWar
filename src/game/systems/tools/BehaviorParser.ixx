export module StarSurvivor.Systems.Tools.BehaviorParser;

import std;

export class BehaviorParser {
public:
    // 解析敌人行为特征字符串
    static void ParseEnemyBehavior(const std::string& behaviorString, 
                                 float& moveSpeed, 
                                 float& attackRate, 
                                 float& healthMultiplier, 
                                 float& damageMultiplier, 
                                 std::vector<std::string>& specialAttacks);
    
    // 解析Boss行为字符串
    static void ParseBossBehavior(const std::string& behaviorString, 
                                float& moveSpeed, 
                                float& attackRate, 
                                float& healthMultiplier, 
                                float& damageMultiplier, 
                                std::vector<std::string>& phases, 
                                std::vector<std::string>& specialAbilities);
    
    // 生成行为字符串
    static std::string GenerateBehaviorString(float moveSpeed, 
                                           float attackRate, 
                                           float healthMultiplier, 
                                           float damageMultiplier, 
                                           const std::vector<std::string>& specialAttacks);
    
private:
    // 解析单个属性
    static float ParseAttribute(const std::string& attribute, const std::string& behaviorString);
    
    // 解析字符串列表
    static void ParseStringList(const std::string& listName, const std::string& behaviorString, 
                              std::vector<std::string>& result);
};