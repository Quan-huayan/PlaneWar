module StarSurvivor.Game.Config;
import std;
import Framework;

namespace {
    // UTF-8 → UTF-16（配置文件文本值统一 UTF-8 存储）
    std::wstring Utf8ToWide(const std::string& utf8) {
        if (utf8.empty()) return {};
        int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
        if (len <= 0) return {};
        std::wstring result(len - 1, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, result.data(), len);
        return result;
    }
}

ConfigManager::ConfigManager(const std::string& envFilePath) {
    ParseEnvFile(envFilePath);
    LoadConfig();
}

void ConfigManager::ParseEnvFile(const std::string& filePath) {
    auto lines = FileUtil::ReadFileLines(filePath);
    if (lines.empty()) {
        std::cerr << "Warning: Could not open config file: " << filePath << std::endl;
        return;
    }

    for (auto& line : lines) {

        // Remove newline character
        size_t newlinePos = line.find('\n');
        if (newlinePos != std::string::npos) {
            line = line.substr(0, newlinePos);
        }

        // Skip empty lines and comments
        if (line.empty() || line[0] == '#') {
            continue;
        }

        // Find the equals sign
        size_t equalsPos = line.find('=');
        if (equalsPos == std::string::npos) {
            continue;
        }

        // Extract key and value
        std::string key = line.substr(0, equalsPos);
        std::string value = line.substr(equalsPos + 1);

        // Trim whitespace
        size_t keyStart = key.find_first_not_of(" \t");
        size_t keyEnd = key.find_last_not_of(" \t");
        if (keyStart != std::string::npos && keyEnd != std::string::npos) {
            key = key.substr(keyStart, keyEnd - keyStart + 1);
        }

        size_t valueStart = value.find_first_not_of(" \t");
        size_t valueEnd = value.find_last_not_of(" \t");
        if (valueStart != std::string::npos && valueEnd != std::string::npos) {
            value = value.substr(valueStart, valueEnd - valueStart + 1);
        }

        configValues[key] = value;
    }
}

void ConfigManager::LoadConfig() {
    // 玩家配置（缺省值与 GameConfig 结构体一致）
    gameConfig.player.moveSpeed = GetFloatValue("PLAYER_MOVE_SPEED", gameConfig.player.moveSpeed);
    gameConfig.player.fireRate = GetFloatValue("PLAYER_FIRE_RATE", gameConfig.player.fireRate);
    gameConfig.player.dashPower = GetFloatValue("PLAYER_DASH_POWER", gameConfig.player.dashPower);
    gameConfig.player.specialCooldownTime = GetFloatValue("PLAYER_SPECIAL_COOLDOWN", gameConfig.player.specialCooldownTime);
    gameConfig.player.maxHealth = GetFloatValue("PLAYER_MAX_HEALTH", gameConfig.player.maxHealth);
    gameConfig.player.maxEnergy = GetFloatValue("PLAYER_MAX_ENERGY", gameConfig.player.maxEnergy);
    gameConfig.player.attack = GetFloatValue("PLAYER_ATTACK", gameConfig.player.attack);
    gameConfig.player.defense = GetFloatValue("PLAYER_DEFENSE", gameConfig.player.defense);

    // 武器配置
    gameConfig.weapon.damage = GetFloatValue("WEAPON_DAMAGE", gameConfig.weapon.damage);
    gameConfig.weapon.fireRate = GetFloatValue("WEAPON_FIRE_RATE", gameConfig.weapon.fireRate);
    gameConfig.weapon.bulletSpeed = GetFloatValue("WEAPON_BULLET_SPEED", gameConfig.weapon.bulletSpeed);

    // 游戏配置（标题 UTF-8 → UTF-16）
    std::string title = GetValue("WINDOW_TITLE", "");
    if (!title.empty()) {
        gameConfig.windowTitle = Utf8ToWide(title);
    }
    gameConfig.windowWidth = GetIntValue("WINDOW_WIDTH", gameConfig.windowWidth);
    gameConfig.windowHeight = GetIntValue("WINDOW_HEIGHT", gameConfig.windowHeight);
    gameConfig.fullscreen = GetBoolValue("FULLSCREEN", gameConfig.fullscreen);

    // 文本字体配置
    std::string fontFamily = GetValue("FONT_FAMILY", "");
    if (!fontFamily.empty()) {
        gameConfig.fontFamily = Utf8ToWide(fontFamily);
    }
    std::string fontLocale = GetValue("FONT_LOCALE", "");
    if (!fontLocale.empty()) {
        gameConfig.fontLocale = Utf8ToWide(fontLocale);
    }

    // 渲染配置（垂直同步 / 后处理效果）
    gameConfig.vsync = GetBoolValue("VSYNC", gameConfig.vsync);
    gameConfig.postProcess = GetValue("POST_PROCESS", gameConfig.postProcess);
}

const GameConfig& ConfigManager::GetConfig() const {
    return gameConfig;
}

std::string ConfigManager::GetValue(const std::string& key, const std::string& defaultValue) const {
    auto it = configValues.find(key);
    if (it != configValues.end()) {
        return it->second;
    }
    return defaultValue;
}

int ConfigManager::GetIntValue(const std::string& key, int defaultValue) const {
    auto it = configValues.find(key);
    if (it != configValues.end()) {
        try {
            return std::stoi(it->second);
        } catch (...) {
            return defaultValue;
        }
    }
    return defaultValue;
}

float ConfigManager::GetFloatValue(const std::string& key, float defaultValue) const {
    auto it = configValues.find(key);
    if (it != configValues.end()) {
        try {
            return std::stof(it->second);
        } catch (...) {
            return defaultValue;
        }
    }
    return defaultValue;
}

bool ConfigManager::GetBoolValue(const std::string& key, bool defaultValue) const {
    auto it = configValues.find(key);
    if (it != configValues.end()) {
        const std::string& value = it->second;
        if (value == "true" || value == "1" || value == "yes") {
            return true;
        }
        if (value == "false" || value == "0" || value == "no") {
            return false;
        }
    }
    return defaultValue;
}
