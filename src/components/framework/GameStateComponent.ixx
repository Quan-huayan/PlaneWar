export module StarSurvivor.Components.GameStateComponent;

import <string>;
import <unordered_map>;
import Framework;

export class GameStateComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "GameState"; }

    enum class GameMode { Survival, Challenge, Tutorial };

    GameMode gameMode = GameMode::Survival;
    float gameTime = 0;
    int score = 0;
    int enemiesKilled = 0;
    int bossesDefeated = 0;
    float difficulty = 1.0f;

    int permanentCurrency = 0;
    std::unordered_map<std::string,bool> unlockedShips;
    std::unordered_map<std::string,bool> unlockedWeapons;
    std::unordered_map<std::string,bool> unlockedAbilities;

    bool isPaused = false;
    bool isGameOver = false;
    bool isBossActive = true; // 暂时设置为true
    bool isUpdating = false;
    bool isGameClear = false;
};
