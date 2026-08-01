export module StarSurvivor.Systems.UpgradeTypes;

import std;

export enum class UpgradeType {
    WeaponDamage, WeaponFireRate, WeaponSpread, WeaponPierce,
    HealthIncrease, MovementSpeed, SpecialCooldown, NewWeapon, NewAbility
};

export struct UpgradeOption {
    UpgradeType type;
    std::wstring name;
    std::wstring description;
    float value = 0;
    std::string icon;
    int tier = 1;
    bool isRare = false;
    bool isMystery = false;
};
