// AssetIds.ixx — 资产 ID 常量（FNV-1a 字符串 hash，消灭 SetAsset 字符串魔数）
// 路径经 assets.manifest 清单运行时解析（代码零路径硬编码）
export module StarSurvivor.AssetIds;

import Utils;

// 战机/武器
export constexpr AssetId AssetPlayer = HashFnv1a("Player");
export constexpr AssetId AssetLaser = HashFnv1a("Laser");
export constexpr AssetId AssetSpreadLaser = HashFnv1a("SpreadLaser");
export constexpr AssetId AssetPiercingBullet = HashFnv1a("PiercingBullet");
export constexpr AssetId AssetMissile = HashFnv1a("Missile");
export constexpr AssetId AssetHomingBullet = HashFnv1a("HomingBullet");
export constexpr AssetId AssetExplosiveBullet = HashFnv1a("ExplosiveBullet");

// 敌人/效果
export constexpr AssetId AssetEliteEnemy = HashFnv1a("EliteEnemy");
export constexpr AssetId AssetBoss = HashFnv1a("Boss");
export constexpr AssetId AssetExplosion = HashFnv1a("Explosion");

// 音频（路径经 ResourceManifest 注册，组件按 ID 经 AudioSystem 加载）
export constexpr AssetId AssetMusicBackground = HashFnv1a("MusicBackground");
export constexpr AssetId AssetSoundPlayerShoot = HashFnv1a("SoundPlayerShoot");
export constexpr AssetId AssetSoundPlayerDamage = HashFnv1a("SoundPlayerDamage");
export constexpr AssetId AssetSoundPlayerDeath = HashFnv1a("SoundPlayerDeath");
export constexpr AssetId AssetSoundPlayerSpecial = HashFnv1a("SoundPlayerSpecial");
export constexpr AssetId AssetSoundPlayerMagic = HashFnv1a("SoundPlayerMagic");
export constexpr AssetId AssetSoundEnemyShoot = HashFnv1a("SoundEnemyShoot");
export constexpr AssetId AssetSoundEnemyDamage = HashFnv1a("SoundEnemyDamage");
export constexpr AssetId AssetSoundEnemyDeath = HashFnv1a("SoundEnemyDeath");
