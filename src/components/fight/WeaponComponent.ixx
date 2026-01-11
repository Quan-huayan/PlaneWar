export module StarSurvivor.Components.WeaponComponent;

import <string>;
import Utils;
import Framework;
import Framework.Scene;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.MissileComponent;

export class WeaponComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Weapon"; };

    enum class WeaponType { BasicLaser, RapidLaser, PiercingLaser, SpreadLaser, Missile, Beam, ExplosiveLaser, HomingLaser, SlowLaser, PoisonLaser };
    enum class FireMode { Single, Triple, Spread, Double, Quad, Octo };

    void Update(float deltaTime) { if (cooldown > 0) cooldown -= deltaTime; }
    bool CanShoot() const { return cooldown <= 0 && (ammo != 0); }
    void Shoot(const PointF& position, float rotation);

    void CreateBasicLaser(const PointF& position, float rotation);
    void CreateSpreadLaser(const PointF& position, float rotation);
    void CreateMissile(const PointF& position, float rotation);

    Scene* GetCurrentScene() const;

    WeaponType weaponType = WeaponType::BasicLaser;
    FireMode fireMode = FireMode::Single;
    float damage = 10.0f;
    float fireRate = 3.0f;
    float bulletSpeed = 500.0f;
    float missileSpeed = 300.0f;
    int ammo = -1;
    float cooldown = 0;

    int level = 1;
    float spreadAngle = 15.0f;
    int projectileCount = 1;
    bool friendly = true; //默认友方，友方武器对敌方伤害
    float damageMultiplier = 1.0f;
    float fireRateMultiplier = 1.0f;
    float spreadMultiplier = 1.0f;
    int pierce = 0;
};
