// CollisionEvents.ixx — 通用碰撞事件，从 StarSurvivor.Events 拆出
export module GameFramework.Physics.Events;

import std;
import Framework.ECS;
import GameFramework.Components.CollisionComponent;

// 碰撞事件
export class CollisionEvent : public ECS::Event {
public:
    ECS::EntityID otherEntity;
    std::shared_ptr<CollisionComponent> collider1 = nullptr;
    std::shared_ptr<CollisionComponent> collider2 = nullptr;

    CollisionEvent(ECS::EntityID other, std::shared_ptr<CollisionComponent> collider1, std::shared_ptr<CollisionComponent> collider2)
        : otherEntity(other), collider1(collider1), collider2(collider2) {}

    constexpr std::string GetName() const override { return "CollisionEvent"; }
};
