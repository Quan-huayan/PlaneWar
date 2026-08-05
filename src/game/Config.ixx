// Config.ixx — 游戏配置（窗口尺寸/玩家数值集中管理）
// 单例：ConfigManager::GetInstance() 首次访问时加载 config 文件
export module StarSurvivor.Game.Config;

import std;

import Framework.Platform;
import Framework.FileUtil;
import Utils;

// 窗口缺省尺寸（game.config 未配置时的回退值；实际运行尺寸以配置为准）
constexpr int DEFAULT_WINDOW_WIDTH = 1200;
constexpr int DEFAULT_WINDOW_HEIGHT = 900;

export struct PlayerConfig {
    float moveSpeed = 300.0f;          // 移动速度
    float fireRate = 3.0f;             // 射击频率（次/秒）
    float dashPower = 500.0f;          // 冲刺力度
    float specialCooldownTime = 10.0f; // 特殊技能冷却（秒）
    float maxHealth = 100.0f;          // 最大生命
    float maxEnergy = 50.0f;           // 最大能量
    float attack = 10.0f;              // 基础攻击
    float defense = 5.0f;              // 基础防御
};

export struct WeaponConfig {
    float damage = 30.0f;      // 子弹伤害
    float fireRate = 3.0f;     // 射速（次/秒）
    float bulletSpeed = 500.0f;// 子弹速度
};

export struct GameConfig {
    PlayerConfig player;
    WeaponConfig weapon;
    std::wstring windowTitle = L"星际幸存者 - Starway Survivor";
    int windowWidth = DEFAULT_WINDOW_WIDTH;
    int windowHeight = DEFAULT_WINDOW_HEIGHT;
    bool fullscreen = false;
    std::wstring fontFamily = L"Microsoft YaHei";  // 默认文本字体（缺省与框架一致）
    std::wstring fontLocale = L"zh-cn";
    bool vsync = true;                        // 垂直同步
    std::string postProcess = "none";         // 后处理效果（none|grayscale|vignette）
};

export class ConfigManager {
private:
    ConfigManager(const std::string& envFilePath);

    std::unordered_map<std::string, std::string> configValues;
    GameConfig gameConfig;

    void ParseEnvFile(const std::string& filePath);
    void LoadConfig();

public:
    // 单例（首次访问时加载 config 文件）
    static ConfigManager& GetInstance() {
        static ConfigManager instance(FileUtil::ResolveFile("assets/game.config"));
        return instance;
    }

    const GameConfig& GetConfig() const;
    std::string GetValue(const std::string& key, const std::string& defaultValue = "") const;
    int GetIntValue(const std::string& key, int defaultValue = 0) const;
    float GetFloatValue(const std::string& key, float defaultValue = 0.0f) const;
    bool GetBoolValue(const std::string& key, bool defaultValue = false) const;
};
