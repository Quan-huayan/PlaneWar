module StarSurvivor.Components.PickupComponent;

import Framework;
import StarSurvivor.Events;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.ShieldComponent;
import StarSurvivor.Components.WeaponComponent;

// PickupComponent definitions

void PickupComponent::Update(float deltaTime) {
    lifetime -= deltaTime;
    if (lifetime <= 0) {
        // DeferDestroy：立即失活 + 帧末统一销毁（不经事件）
        ECS::GetCoordinator().DeferDestroy(entityID);
    }
    animationTime += deltaTime;
}

void PickupComponent::Picked(ECS::EntityID entityPick)
{
    auto player = ECS::GetCoordinator().GetComponent<PlayerShipComponent>(entityPick);
    if(player)
    {
        switch(type)
        {
        case PickupType::Health:
            {
                auto property = ECS::GetCoordinator().GetComponent<PropertyComponent>(entityPick);
                if(property && property->HasProperty(PropertyType::Health))
                {
                    property->ModifyCurrentValue(PropertyType::Health, value);
                    break;
                }
            }
            return;
        case PickupType::Shield:
            {
                auto property = ECS::GetCoordinator().GetComponent<PropertyComponent>(entityPick);
                if(property)
                {
                    // 如果没有护盾属性，添加一个
                    if(!property->HasProperty(PropertyType::Shield)) {
                        property->AddProperty(PropertyType::Shield, value * 2, value);
                    } else {
                        property->ModifyCurrentValue(PropertyType::Shield, value);
                    }

                    // 如果没有ShieldComponent，添加一个
                    if(!ECS::GetCoordinator().GetComponentManager().HasComponent<ShieldComponent>(entityPick)) {
                        ECS::GetCoordinator().AddComponent<ShieldComponent>(entityPick, ShieldComponent{});
                    }
                    break;
                }
            }
            return;
        case PickupType::Energy:
            {
                auto property = ECS::GetCoordinator().GetComponent<PropertyComponent>(entityPick);
                if(property && property->HasProperty(PropertyType::Energy))
                {
                    property->ModifyCurrentValue(PropertyType::Energy, value);
                    break;
                }
            }
            return;
        case PickupType::Weapon:
            {
                auto weapon = ECS::GetCoordinator().GetComponent<WeaponComponent>(entityPick);
                if(weapon)
                {
                    // 根据value值升级武器类型
                    int weaponLevel = static_cast<int>(value);
                    if(weaponLevel > 0 && weaponLevel < static_cast<int>(WeaponComponent::WeaponType::PoisonLaser) + 1)
                    {
                        weapon->weaponType = static_cast<WeaponComponent::WeaponType>(weaponLevel - 1);
                    }
                    break;
                }
            }
            return;
        case PickupType::Upgrade:
            {
                auto weapon = ECS::GetCoordinator().GetComponent<WeaponComponent>(entityPick);
                if(weapon)
                {
                    // 根据value值升级武器属性
                    switch(static_cast<int>(value))
                    {
                    case 0: // 升级伤害
                        weapon->damageMultiplier += 0.2f;
                        break;
                    case 1: // 升级射速
                        weapon->fireRateMultiplier += 0.2f;
                        break;
                    case 2: // 升级子弹速度
                        weapon->bulletSpeed += 50.0f;
                        break;
                    case 3: // 升级散射角度
                        weapon->spreadMultiplier += 0.1f;
                        break;
                    case 4: // 升级穿透
                        weapon->pierce += 1;
                        break;
                    }
                    break;
                }
            }
            return;
        default:
            return;
        }
        // 拾取生效后销毁自身：DeferDestroy（立即失活 + 帧末统一销毁）
        ECS::GetCoordinator().DeferDestroy(entityID);
    }
}