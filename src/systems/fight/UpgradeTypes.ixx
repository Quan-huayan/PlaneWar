export module StarSurvivor.Systems.UpgradeTypes;

export enum class UpgradeType {
    WeaponDamage, WeaponFireRate, WeaponSpread, WeaponPierce,
    HealthIncrease, MovementSpeed, SpecialCooldown, NewWeapon, NewAbility
};

export struct UpgradeOption {
    UpgradeType type;
    std::string name;
    std::string description;
    float value = 0;
    std::string icon;
    int tier = 1;
    bool isRare = false;
    bool isMystery = false;
};
