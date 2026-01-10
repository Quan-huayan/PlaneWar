export module StarSurvivor.Game.Config;

import <string>;
import <unordered_map>;

export struct PlayerConfig {
    float moveSpeed = 300.0f;
    float fireRate = 3.0f;
    float dashPower = 500.0f;
    float specialCooldownTime = 10.0f;
};

export struct GameConfig {
    PlayerConfig player;
    std::string windowTitle = "PlaneWar";
    int windowWidth = 800;
    int windowHeight = 600;
    bool fullscreen = false;
};

export class ConfigManager {
private:
    std::unordered_map<std::string, std::string> configValues;
    GameConfig gameConfig;

    void ParseEnvFile(const std::string& filePath);
    void LoadConfig();

public:
    ConfigManager(const std::string& envFilePath);
    ~ConfigManager() = default;

    const GameConfig& GetConfig() const;
    std::string GetValue(const std::string& key, const std::string& defaultValue = "") const;
    int GetIntValue(const std::string& key, int defaultValue = 0) const;
    float GetFloatValue(const std::string& key, float defaultValue = 0.0f) const;
    bool GetBoolValue(const std::string& key, bool defaultValue = false) const;
};
