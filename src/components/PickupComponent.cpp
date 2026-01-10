module StarSurvivor.Components.PickupComponent;

import Framework;
import StarSurvivor.Events;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;

// PickupComponent definitions

void PickupComponent::Update(float deltaTime) {
    lifetime -= deltaTime;
    if (lifetime <= 0) {
        ECS::GetCoordinator().GetEventManager().Emit<EntityDestroyedEvent>(entityID);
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
            break;
            return;
        case PickupType::Energy:
            break;
            return;
        default:
            return;
        }
        ECS::GetCoordinator().GetEventManager().Emit<EntityDestroyedEvent>(entityID);
    }
}