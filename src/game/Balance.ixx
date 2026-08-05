// Balance.ixx — 游戏平衡常量（消灭魔数：可调参/重复出现的数值集中定义）
// 策略：平衡数值与规则数值收敛为具名常量；视图一次性布局坐标为例外
export module StarSurvivor.Balance;

import std;

// ===== 碰撞规则 =====
export constexpr float PlayerCollisionDamage = 10.0f;  // 玩家受碰撞基础伤害
export constexpr float EnemyCollisionDamage = 20.0f;   // 敌人受碰撞伤害
export constexpr int DropChancePercent = 30;           // 敌人死亡掉落概率（%）
export constexpr int MaxPierceCount = 3;               // 子弹最大穿透次数
export constexpr float ExpScoreRatio = 0.5f;           // 经验 = 分数 × 此系数

// ===== 通用游戏数值 =====
export constexpr float HealthBarHitFlashSeconds = 0.5f;  // 受击闪白时长（秒）
export constexpr float EffectLifetime = 0.5f;            // 特效默认存活时长（秒）
export constexpr float ExplosionParticleCount = 10.0f;   // 爆炸粒子数量
export constexpr float ExplosionParticleSpeed = 72.0f;   // 爆炸粒子速度

// ===== 魔法 =====
export constexpr float MagicElementalDamage = 15.0f;    // 元素魔法单发伤害
export constexpr int MagicElementalProjectiles = 8;     // 元素魔法弹幕数量
export constexpr float MagicShadowDamage = 40.0f;       // 暗影魔法伤害
export constexpr float MagicHealAmount = 20.0f;         // 生命魔法治疗量
export constexpr float MagicArcaneEnergyRestore = 50.0f;// 奥术魔法能量恢复
export constexpr float MagicInvincibleDuration = 2.0f;  // 时空魔法无敌时长（秒）
export constexpr int MagicXpPerCorrectAnswer = 10;      // 知识测验每题正确奖励魔法经验

// ===== 敌人生成 =====
export constexpr float EnemySpawnMargin = 50.0f;   // 敌人屏幕边缘生成边距
