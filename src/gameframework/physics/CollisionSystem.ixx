// CollisionSystem.ixx — 通用碰撞检测（AABB 快速剔除 + 组件内 OBB 精确检测）
// 只负责检测并发出 CollisionEvent；伤害/计分/掉落等游戏规则由具体层订阅处理
export module GameFramework.Physics.CollisionSystem;

import std;

import Framework;
import GameFramework.Components.CollisionComponent;
import GameFramework.Components.TransformComponent;
import GameFramework.Physics.Events;

// 碰撞检测系统
export class CollisionSystem : public ECS::System {
public:
    void Initialize() override;
    void Update(float deltaTime) override;
    void CheckCollision(ECS::EntityID entity1, ECS::EntityID entity2);
private:
    // 实体 AABBs
    struct Entry {
        ECS::EntityID id;
        float minX, maxX, minY, maxY;

        // 用于排序
        bool operator<(const Entry& other) const {
            return minX < other.minX;
        }
    };
    void CheckGridPairs(const std::vector<Entry>& gridA, const std::vector<Entry>& gridB);
};
