module StarSurvivor.Game.Config;
import <sstream>;
import <iostream>;
import <cstdio>;

ConfigManager::ConfigManager(const std::string& envFilePath) {
    ParseEnvFile(envFilePath);
    LoadConfig();
}

void ConfigManager::ParseEnvFile(const std::string& filePath) {
    FILE* file = fopen(filePath.c_str(), "r");
    if (!file) {
        std::cerr << "Warning: Could not open config file: " << filePath << std::endl;
        return;
    }

    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), file)) {
        std::string line(buffer);
        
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

    fclose(file);
}

void ConfigManager::LoadConfig() {
    // Load player config
    gameConfig.player.moveSpeed = GetFloatValue("PLAYER_MOVE_SPEED", 300.0f);
    gameConfig.player.fireRate = GetFloatValue("PLAYER_FIRE_RATE", 3.0f);
    gameConfig.player.dashPower = GetFloatValue("PLAYER_DASH_POWER", 500.0f);
    gameConfig.player.specialCooldownTime = GetFloatValue("PLAYER_SPECIAL_COOLDOWN", 10.0f);

    // Load game config
    gameConfig.windowTitle = GetValue("WINDOW_TITLE", "PlaneWar");
    gameConfig.windowWidth = GetIntValue("WINDOW_WIDTH", 800);
    gameConfig.windowHeight = GetIntValue("WINDOW_HEIGHT", 600);
    gameConfig.fullscreen = GetBoolValue("FULLSCREEN", false);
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