export module StarSurvivor.Components.WeaponComponent;

import std;

import Utils;
import Framework;
import GameFramework.Scene;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.MissileComponent;

export class WeaponComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Weapon"; };

    enum class WeaponType { BasicLaser, RapidLaser, PiercingLaser, SpreadLaser, Missile, Beam, ExplosiveLaser, HomingLaser, SlowLaser, PoisonLaser };
    enum class FireMode { Single, Triple, Spread, Double, Quad, Octo };
    static const char* WeaponTypeToString(WeaponType t) {
        switch (t) {
        case WeaponType::BasicLaser: return "BasicLaser";
        case WeaponType::RapidLaser: return "RapidLaser";
        case WeaponType::PiercingLaser: return "PiercingLaser";
        case WeaponType::SpreadLaser: return "SpreadLaser";
        case WeaponType::Missile: return "Missile";
        case WeaponType::Beam: return "Beam";
        case WeaponType::ExplosiveLaser: return "ExplosiveLaser";
        case WeaponType::HomingLaser: return "HomingLaser";
        case WeaponType::SlowLaser: return "SlowLaser";
        case WeaponType::PoisonLaser: return "PoisonLaser";
        }
        return "BasicLaser";
    }
    static WeaponType StringToWeaponType(const std::string& s) {
        if (s == "RapidLaser") return WeaponType::RapidLaser;
        if (s == "PiercingLaser") return WeaponType::PiercingLaser;
        if (s == "SpreadLaser") return WeaponType::SpreadLaser;
        if (s == "Missile") return WeaponType::Missile;
        if (s == "Beam") return WeaponType::Beam;
        if (s == "ExplosiveLaser") return WeaponType::ExplosiveLaser;
        if (s == "HomingLaser") return WeaponType::HomingLaser;
        if (s == "SlowLaser") return WeaponType::SlowLaser;
        if (s == "PoisonLaser") return WeaponType::PoisonLaser;
        return WeaponType::BasicLaser;
    }
    static const char* FireModeToString(FireMode m) {
        switch (m) {
        case FireMode::Single: return "Single";
        case FireMode::Triple: return "Triple";
        case FireMode::Spread: return "Spread";
        case FireMode::Double: return "Double";
        case FireMode::Quad: return "Quad";
        case FireMode::Octo: return "Octo";
        }
        return "Single";
    }
    static FireMode StringToFireMode(const std::string& s) {
        if (s == "Triple") return FireMode::Triple;
        if (s == "Spread") return FireMode::Spread;
        if (s == "Double") return FireMode::Double;
        if (s == "Quad") return FireMode::Quad;
        if (s == "Octo") return FireMode::Octo;
        return FireMode::Single;
    }
    void Serialize(Json::JsonValue& out) const override {
        out.Set("weaponType", Json::JsonValue::MakeString(WeaponTypeToString(weaponType)));
        out.Set("fireMode", Json::JsonValue::MakeString(FireModeToString(fireMode)));
        out.Set("damage", Json::JsonValue::MakeNumber(damage));
        out.Set("fireRate", Json::JsonValue::MakeNumber(fireRate));
        out.Set("bulletSpeed", Json::JsonValue::MakeNumber(bulletSpeed));
        out.Set("ammo", Json::JsonValue::MakeNumber(ammo));
        out.Set("friendly", Json::JsonValue::MakeBool(friendly));
    }
    void Deserialize(const Json::JsonValue& in) override {
        // 缺失字段保留默认值（Prefab 可省略非必需字段，如敌人武器的 bulletSpeed）
        auto& wt = in.Get("weaponType");
        if (wt.IsString()) weaponType = StringToWeaponType(wt.AsString());
        auto& fm = in.Get("fireMode");
        if (fm.IsString()) fireMode = StringToFireMode(fm.AsString());
        damage = in.GetNumberOr("damage", damage);
        fireRate = in.GetNumberOr("fireRate", fireRate);
        bulletSpeed = in.GetNumberOr("bulletSpeed", bulletSpeed);
        ammo = static_cast<int>(in.GetNumberOr("ammo", static_cast<float>(ammo)));
        friendly = in.GetBoolOr("friendly", friendly);
    }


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
