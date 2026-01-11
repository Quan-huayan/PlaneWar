export module StarSurvivor.Components.BossComponent;

import <string>;
import <memory>;
import <vector>;
import Framework;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Systems.Tools.BehaviorParser;

export class BossComponent : public EnemyComponent {
public:
    enum class BossPhase {
        Phase1,
        Phase2,
        Phase3
    };
    constexpr std::string GetName() const override { return "Boss"; }
    void Start();
    void Update(float deltaTime);
    void TransitionToPhase(BossPhase newPhase);
    void UpdatePhaseBehavior(float deltaTime);
    void PerformSpecialAttack();
    void PerformDoubleAttack();
    void PerformRapidFire();
    
    // 行为字符串相关方法
    void SetBehaviorString(const std::string& behaviorString);
    std::string GetBehaviorString() const;

    BossPhase currentPhase = BossPhase::Phase1;
    float phaseHealthThreshold = 0;
    float phaseHealthThreshold2 = 0;
    float phaseTimer = 0;
    std::vector<std::string> specialAttacks;
    
    // 行为字符串
    std::string behaviorString;
    std::vector<std::string> phases;
    std::vector<std::string> specialAbilities;
};