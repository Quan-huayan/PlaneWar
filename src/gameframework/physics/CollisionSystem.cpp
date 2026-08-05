// CollisionSystem.cpp — 通用碰撞检测实现
module GameFramework.Physics.CollisionSystem;

import std;

import Logger;
import Utils;
import GameFramework.Components.CollisionComponent;
import GameFramework.Components.TransformComponent;
import GameFramework.Physics.Events;

// 碰撞检测系统
void CollisionSystem::Initialize() {
    RequireComponent<CollisionComponent>();
    RequireComponent<TransformComponent>();
}

void CollisionSystem::Update(float deltaTime) {
    // 获取所有碰撞体
    auto entities_set = GetEntities();

    // 并行构建AABB列表
    auto write_mutex = std::make_shared<std::mutex>();

    std::vector<Entry> entries(entities_set.size());
    std::atomic<size_t> current_index(0);            // 原子计数器

    std::for_each(std::execution::par_unseq,
                    entities_set.begin(), entities_set.end(),
                    [&current_index, &entries, write_mutex](auto id) {
        auto collider = ECS::GetCoordinator().GetComponent<CollisionComponent>(id);
        auto transform = ECS::GetCoordinator().GetComponent<TransformComponent>(id);
        if (!collider || !transform) return;

        collider->transform = transform;
        RectF r = collider->GetWorldRect();

        Entry entry{id, r.left, r.right, r.top, r.bottom};

        size_t idx = current_index.fetch_add(1, std::memory_order_relaxed);
        entries[idx] = std::move(entry);
    });

    entries.resize(current_index);

    if (entries.empty()) return;

    // 并行排序
    std::sort(std::execution::par_unseq, entries.begin(), entries.end(),
                [](const Entry& a, const Entry& b) { return a.minX < b.minX; });

    // 根据规模选择算法
    size_t entity_count = entries.size();

    if (entity_count < 60) {
        // 小规模：串行检测
        // 网格优化太强：同样数量(100)从3ms干到0.8ms
        for (size_t i = 0; i < entries.size(); ++i) {
            const auto& a = entries[i];
            for (size_t j = i + 1; j < entries.size(); ++j) {
                const auto& b = entries[j];
                if (b.minX > a.maxX) break;

                if (b.minY <= a.maxY && b.maxY >= a.minY) {
                    CheckCollision(a.id, b.id);
                }
            }
        }
    } else {
        // 大规模：空间分区+并行检测
        const size_t n = entries.size();

        // 1. 计算空间范围
        float minX = std::numeric_limits<float>::max();
        float maxX = std::numeric_limits<float>::lowest();
        float minY = std::numeric_limits<float>::max();
        float maxY = std::numeric_limits<float>::lowest();

        // 并行计算边界
        std::for_each(std::execution::par_unseq, entries.begin(), entries.end(),
                    [&minX, &maxX, &minY, &maxY](const Entry& e) {
            minX = std::min(minX, e.minX);
            maxX = std::max(maxX, e.maxX);
            minY = std::min(minY, e.minY);
            maxY = std::max(maxY, e.maxY);
        });

        // 2. 动态确定网格大小（基于实体密度）
        constexpr float TARGET_CELL_SIZE = 100.0f; // 每个网格目标大小
        float worldWidth = maxX - minX;
        float worldHeight = maxY - minY;

        int gridX = std::max(1, static_cast<int>(worldWidth / TARGET_CELL_SIZE));
        int gridY = std::max(1, static_cast<int>(worldHeight / TARGET_CELL_SIZE));
        gridX = std::min(gridX, 32); // 限制最大网格数
        gridY = std::min(gridY, 32);

        int gridCells = gridX * gridY;
        std::vector<std::vector<Entry>> grid(gridCells);

        float cellWidth = worldWidth / gridX;
        float cellHeight = worldHeight / gridY;

        // 3. 并行分配实体到网格
        auto grid_mutex = std::make_shared<std::vector<std::mutex>>(gridCells);

        std::for_each(std::execution::par_unseq, entries.begin(), entries.end(),
                    [&](const Entry& e) {
            // 计算实体跨越的网格范围
            int startX = std::max(0, static_cast<int>((e.minX - minX) / cellWidth));
            int endX = std::min(gridX - 1, static_cast<int>((e.maxX - minX) / cellWidth));
            int startY = std::max(0, static_cast<int>((e.minY - minY) / cellHeight));
            int endY = std::min(gridY - 1, static_cast<int>((e.maxY - minY) / cellHeight));

            for (int x = startX; x <= endX; ++x) {
                for (int y = startY; y <= endY; ++y) {
                    int index = x + y * gridX;
                    std::scoped_lock lock((*grid_mutex)[index]);
                    grid[index].push_back(e);
                }
            }
        });

        // 4. 并行检测每个网格内的碰撞
        std::vector<std::future<void>> grid_futures;

        for (int i = 0; i < gridCells; ++i) {
            grid_futures.push_back(std::async(std::launch::async,
                [this, &grid, i]() {
                    auto& cell_entries = grid[i];
                    if (cell_entries.size() <= 1) return;

                    // 对小网格使用串行检测
                    for (size_t i = 0; i < cell_entries.size(); ++i) {
                        for (size_t j = i + 1; j < cell_entries.size(); ++j) {
                            const auto& a = cell_entries[i];
                            const auto& b = cell_entries[j];

                            // 快速AABB检测
                            if (b.minX <= a.maxX && b.maxX >= a.minX &&
                                b.minY <= a.maxY && b.maxY >= a.minY) {
                                CheckCollision(a.id, b.id);
                            }
                        }
                    }
                }
            ));
        }

        // 5. 并行检测相邻网格间的碰撞
        std::vector<std::future<void>> neighbor_futures;

        // 只检测每个网格与右侧和下侧邻居的碰撞
        for (int y = 0; y < gridY; ++y) {
            for (int x = 0; x < gridX; ++x) {
                int current = x + y * gridX;

                // 检测右侧邻居
                if (x + 1 < gridX) {
                    int right = (x + 1) + y * gridX;
                    neighbor_futures.push_back(std::async(std::launch::async,
                        [this, &grid, current, right]() {
                            CheckGridPairs(grid[current], grid[right]);
                        }
                    ));
                }

                // 检测下侧邻居
                if (y + 1 < gridY) {
                    int down = x + (y + 1) * gridX;
                    neighbor_futures.push_back(std::async(std::launch::async,
                        [this, &grid, current, down]() {
                            CheckGridPairs(grid[current], grid[down]);
                        }
                    ));
                }

                // 检测右下角邻居（对角线）
                if (x + 1 < gridX && y + 1 < gridY) {
                    int downRight = (x + 1) + (y + 1) * gridX;
                    neighbor_futures.push_back(std::async(std::launch::async,
                        [this, &grid, current, downRight]() {
                            CheckGridPairs(grid[current], grid[downRight]);
                        }
                    ));
                }
            }
        }

        // 等待所有检测完成
        for (auto& f : grid_futures) f.wait();
        for (auto& f : neighbor_futures) f.wait();
    }

}


void CollisionSystem::CheckCollision(ECS::EntityID entity1, ECS::EntityID entity2) {
    auto collider1 = ECS::GetCoordinator().GetComponent<CollisionComponent>(entity1);
    auto collider2 = ECS::GetCoordinator().GetComponent<CollisionComponent>(entity2);

    if (!collider1 || !collider2) return;

    // 更新变换指针
    auto transform1 = ECS::GetCoordinator().GetComponent<TransformComponent>(entity1);
    auto transform2 = ECS::GetCoordinator().GetComponent<TransformComponent>(entity2);

    if (!transform1 || !transform2) return;

    collider1->transform = transform1;
    collider2->transform = transform2;

    if (collider1->CheckCollision(*collider2)) {
        ECS::GetCoordinator().GetEventManager().Emit<CollisionEvent>(entity1, entity2, collider1, collider2);
    }
}

// 检测两个网格间的碰撞对
void CollisionSystem::CheckGridPairs(const std::vector<Entry>& gridA, const std::vector<Entry>& gridB) {
    if (gridA.empty() || gridB.empty()) return;

    // 对小网格使用双层循环
    for (const auto& a : gridA) {
        for (const auto& b : gridB) {
            // 快速AABB检测
            if (b.minX <= a.maxX && b.maxX >= a.minX &&
                b.minY <= a.maxY && b.maxY >= a.minY) {
                CheckCollision(a.id, b.id);
            }
        }
    }
}
