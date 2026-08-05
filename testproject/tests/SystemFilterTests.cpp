// ECS 过滤语义测试：RequireComponent 后的系统实体匹配
#include <string>
#include "gtest/gtest.h"

import Framework.ECS;
// 回归目标：signatures 表从未填充导致所有系统恒匹配所有实体的问题
// gtest 头文件包含在下方（gtest 非模块）

namespace ECS {

class FilterComponentA : public Component {
public:
    std::string GetName() const override { return "FilterComponentA"; }
};

class FilterComponentB : public Component {
public:
    std::string GetName() const override { return "FilterComponentB"; }
};

class FilterComponentC : public Component {
public:
    std::string GetName() const override { return "FilterComponentC"; }
};

// 要求 A+B 的系统
class RequiresABSystem : public System {
public:
    void Initialize() override {
        RequireComponent<FilterComponentA>();
        RequireComponent<FilterComponentB>();
    }
    void Update(float deltaTime) override {}
    std::string GetName() const { return "RequiresABSystem"; }
};

namespace {

TEST(SystemFilterTest, RequireComponentFiltersEntities) {
    auto& coordinator = Coordinator::GetInstance();
    coordinator.Initialize();
    coordinator.RegisterComponent<FilterComponentA>();
    coordinator.RegisterComponent<FilterComponentB>();
    coordinator.RegisterComponent<FilterComponentC>();

    // 先注册系统并完成 RequireComponent（模拟游戏初始化顺序）
    auto system = coordinator.RegisterSystem<RequiresABSystem>();
    ASSERT_NE(system, nullptr);
    system->Initialize();
    coordinator.RefreshSystemMatches();

    // 实体：A 独有、A+B、A+B+C、空实体
    auto eA = coordinator.CreateEntity().lock();
    auto eAB = coordinator.CreateEntity().lock();
    auto eABC = coordinator.CreateEntity().lock();
    auto eEmpty = coordinator.CreateEntity().lock();
    ASSERT_NE(eA, nullptr);
    ASSERT_NE(eAB, nullptr);
    ASSERT_NE(eABC, nullptr);
    ASSERT_NE(eEmpty, nullptr);

    coordinator.AddComponent<FilterComponentA>(eA->GetID());
    coordinator.AddComponent<FilterComponentA>(eAB->GetID());
    coordinator.AddComponent<FilterComponentB>(eAB->GetID());
    coordinator.AddComponent<FilterComponentA>(eABC->GetID());
    coordinator.AddComponent<FilterComponentB>(eABC->GetID());
    coordinator.AddComponent<FilterComponentC>(eABC->GetID());

    auto matched = system->GetEntities();
    EXPECT_EQ(matched.size(), 2);
    EXPECT_NE(matched.find(eAB->GetID()), matched.end());
    EXPECT_NE(matched.find(eABC->GetID()), matched.end());
    EXPECT_EQ(matched.find(eA->GetID()), matched.end());
    EXPECT_EQ(matched.find(eEmpty->GetID()), matched.end());
}

TEST(SystemFilterTest, AddRemoveComponentUpdatesMembership) {
    auto& coordinator = Coordinator::GetInstance();
    coordinator.Initialize();
    coordinator.RegisterComponent<FilterComponentA>();
    coordinator.RegisterComponent<FilterComponentB>();

    auto system = coordinator.RegisterSystem<RequiresABSystem>();
    system->Initialize();
    coordinator.RefreshSystemMatches();

    auto entity = coordinator.CreateEntity().lock();
    ASSERT_NE(entity, nullptr);
    EntityID id = entity->GetID();

    // 只有 A：不匹配
    coordinator.AddComponent<FilterComponentA>(id);
    EXPECT_TRUE(system->GetEntities().empty());

    // 补上 B：匹配
    coordinator.AddComponent<FilterComponentB>(id);
    EXPECT_EQ(system->GetEntities().size(), 1);

    // 移除 B：不再匹配
    coordinator.RemoveComponent<FilterComponentB>(id);
    EXPECT_TRUE(system->GetEntities().empty());

    // 再补回：重新匹配
    coordinator.AddComponent<FilterComponentB>(id);
    EXPECT_EQ(system->GetEntities().size(), 1);
}

TEST(SystemFilterTest, ExistingEntitiesMatchedAfterRegistration) {
    auto& coordinator = Coordinator::GetInstance();
    coordinator.Initialize();
    coordinator.RegisterComponent<FilterComponentA>();
    coordinator.RegisterComponent<FilterComponentB>();

    // 实体先于系统注册存在
    auto entity = coordinator.CreateEntity().lock();
    ASSERT_NE(entity, nullptr);
    coordinator.AddComponent<FilterComponentA>(entity->GetID());
    coordinator.AddComponent<FilterComponentB>(entity->GetID());

    auto system = coordinator.RegisterSystem<RequiresABSystem>();
    system->Initialize();
    coordinator.RefreshSystemMatches();

    EXPECT_EQ(system->GetEntities().size(), 1);
}

}  // namespace
}  // namespace ECS
