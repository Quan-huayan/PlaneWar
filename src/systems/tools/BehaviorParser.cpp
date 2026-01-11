module StarSurvivor.Systems.Tools.BehaviorParser;

import <string>;
import <vector>;
import <sstream>;
import <regex>;
import <algorithm>;

// 解析敌人行为特征字符串
void BehaviorParser::ParseEnemyBehavior(const std::string& behaviorString, 
                                     float& moveSpeed, 
                                     float& attackRate, 
                                     float& healthMultiplier, 
                                     float& damageMultiplier, 
                                     std::vector<std::string>& specialAttacks) {
    // 解析基本属性
    moveSpeed = ParseAttribute("moveSpeed", behaviorString);
    attackRate = ParseAttribute("attackRate", behaviorString);
    healthMultiplier = ParseAttribute("health", behaviorString);
    damageMultiplier = ParseAttribute("damage", behaviorString);
    
    // 解析特殊攻击
    ParseStringList("attacks", behaviorString, specialAttacks);
}

// 解析Boss行为字符串
void BehaviorParser::ParseBossBehavior(const std::string& behaviorString, 
                                    float& moveSpeed, 
                                    float& attackRate, 
                                    float& healthMultiplier, 
                                    float& damageMultiplier, 
                                    std::vector<std::string>& phases, 
                                    std::vector<std::string>& specialAbilities) {
    // 解析基本属性
    moveSpeed = ParseAttribute("moveSpeed", behaviorString);
    attackRate = ParseAttribute("attackRate", behaviorString);
    healthMultiplier = ParseAttribute("health", behaviorString);
    damageMultiplier = ParseAttribute("damage", behaviorString);
    
    // 解析相位
    ParseStringList("phases", behaviorString, phases);
    
    // 解析特殊能力
    ParseStringList("abilities", behaviorString, specialAbilities);
}

// 生成行为字符串
std::string BehaviorParser::GenerateBehaviorString(float moveSpeed, 
                                               float attackRate, 
                                               float healthMultiplier, 
                                               float damageMultiplier, 
                                               const std::vector<std::string>& specialAttacks) {
    std::stringstream ss;
    
    ss << "moveSpeed:" << moveSpeed << ";";
    ss << "attackRate:" << attackRate << ";";
    ss << "health:" << healthMultiplier << ";";
    ss << "damage:" << damageMultiplier << ";";
    
    if (!specialAttacks.empty()) {
        ss << "attacks:";
        for (size_t i = 0; i < specialAttacks.size(); ++i) {
            ss << specialAttacks[i];
            if (i < specialAttacks.size() - 1) {
                ss << ",";
            }
        }
        ss << ";";
    }
    
    return ss.str();
}

// 解析单个属性
float BehaviorParser::ParseAttribute(const std::string& attribute, const std::string& behaviorString) {
    std::regex attrRegex(attribute + ":([0-9.]+);");
    std::smatch match;
    
    if (std::regex_search(behaviorString, match, attrRegex)) {
        return std::stof(match[1]);
    }
    
    // 默认值
    if (attribute == "moveSpeed") return 100.0f;
    if (attribute == "attackRate") return 1.0f;
    if (attribute == "health") return 1.0f;
    if (attribute == "damage") return 1.0f;
    
    return 1.0f;
}

// 解析字符串列表
void BehaviorParser::ParseStringList(const std::string& listName, const std::string& behaviorString, 
                                  std::vector<std::string>& result) {
    std::regex listRegex(listName + ":([^;]+);");
    std::smatch match;
    
    if (std::regex_search(behaviorString, match, listRegex)) {
        std::string listStr = match[1];
        std::stringstream ss(listStr);
        std::string item;
        
        while (std::getline(ss, item, ',')) {
            // 去除空格
            item.erase(std::remove_if(item.begin(), item.end(), ::isspace), item.end());
            if (!item.empty()) {
                result.push_back(item);
            }
        }
    }
}