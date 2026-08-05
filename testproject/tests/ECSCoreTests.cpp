// ECS 核心测试：组件增删查、实体生命周期、事件发布订阅
#include <memory>
#include <string>
#include <functional>
#include "gtest/gtest.h"

import Framework.ECS;
// gtest 头文件包含在下方（gtest 非模块）

namespace ECS {

// 测试组件
class TestComponentA : public Component {
public:
    std::string GetName() const override { return "TestComponentA"; }
    int value = 42;
};

class TestComponentB : public Component {
public:
    std::string GetName() const override { return "TestComponentB"; }
    float speed = 1.5f;
};

// 测试事件
class TestEvent : public Event {
public:
    TestEvent(int payload = 0) : data(payload) {}
    std::string GetName() const override { return "TestEvent"; }
    int data;
};

namespace {

// 每个测试前重建 Coordinator（单例，Initialize 会重建内部管理器）
class ECSFixture : public ::testing::Test {
protected:
    void SetUp() override {
        Coordinator::GetInstance().Initialize();
    }
};

TEST_F(ECSFixture, ComponentAddGetRemove) {
    auto& coordinator = Coordinator::GetInstance();
    coordinator.RegisterComponent<TestComponentA>();

    auto entityWeak = coordinator.CreateEntity();
    auto entity = entityWeak.lock();
    ASSERT_NE(entity, nullptr);
    EntityID id = entity->GetID();

    // 添加前查询为空
    EXPECT_EQ(coordinator.GetComponent<TestComponentA>(id), nullptr);

    // 添加组件并取值
    auto comp = coordinator.AddComponent<TestComponentA>(id);
    ASSERT_NE(comp, nullptr);
    comp->value = 100;
    auto fetched = coordinator.GetComponent<TestComponentA>(id);
    ASSERT_NE(fetched, nullptr);
    EXPECT_EQ(fetched->value, 100);

    // 移除后查询为空
    coordinator.RemoveComponent<TestComponentA>(id);
    EXPECT_EQ(coordinator.GetComponent<TestComponentA>(id), nullptr);
}

TEST_F(ECSFixture, EntityLifecycle) {
    auto& coordinator = Coordinator::GetInstance();
    coordinator.RegisterComponent<TestComponentA>();

    auto e1 = coordinator.CreateEntity().lock();
    auto e2 = coordinator.CreateEntity().lock();
    ASSERT_NE(e1, nullptr);
    ASSERT_NE(e2, nullptr);
    EXPECT_NE(e1->GetID(), e2->GetID());
    EXPECT_EQ(coordinator.GetAllEntities().size(), 2);

    // 销毁后不可再取
    EntityID id1 = e1->GetID();
    coordinator.DestroyEntity(id1);
    EXPECT_EQ(coordinator.GetEntity(id1).lock(), nullptr);
    EXPECT_EQ(coordinator.GetAllEntities().size(), 1);

    // 全部销毁
    coordinator.DestroyAllEntities();
    EXPECT_TRUE(coordinator.GetAllEntities().empty());
}

TEST_F(ECSFixture, GetEntitiesWithComponents) {
    auto& coordinator = Coordinator::GetInstance();
    coordinator.RegisterComponent<TestComponentA>();
    coordinator.RegisterComponent<TestComponentB>();

    auto eOnlyA = coordinator.CreateEntity().lock();
    auto eAB = coordinator.CreateEntity().lock();
    auto eBoth = coordinator.CreateEntity().lock();
    ASSERT_NE(eOnlyA, nullptr);
    ASSERT_NE(eAB, nullptr);
    ASSERT_NE(eBoth, nullptr);

    coordinator.AddComponent<TestComponentA>(eOnlyA->GetID());
    coordinator.AddComponent<TestComponentA>(eAB->GetID());
    coordinator.AddComponent<TestComponentB>(eAB->GetID());
    // eBoth 无组件

    auto withA = coordinator.GetEntitiesWithComponents<TestComponentA>();
    EXPECT_EQ(withA.size(), 2);

    auto withB = coordinator.GetEntitiesWithComponents<TestComponentB>();
    EXPECT_EQ(withB.size(), 1);
    EXPECT_EQ(withB[0], eAB->GetID());

    auto withAB = coordinator.GetEntitiesWithComponents<TestComponentA, TestComponentB>();
    EXPECT_EQ(withAB.size(), 1);
    EXPECT_EQ(withAB[0], eAB->GetID());
}

TEST_F(ECSFixture, EventPublishSubscribe) {
    auto& coordinator = Coordinator::GetInstance();
    auto& eventManager = coordinator.GetEventManager();

    int receivedCount = 0;
    int lastPayload = -1;
    EntityID lastSource = INVALID_ENTITY_ID;

    eventManager.Subscribe<TestEvent>([&](EntityID source, std::shared_ptr<TestEvent> event) {
        receivedCount++;
        lastPayload = event->data;
        lastSource = source;
    });

    eventManager.Emit<TestEvent>(7, 123);
    EXPECT_EQ(receivedCount, 0);  // 队列事件未处理前不应触发

    coordinator.ProcessEvents();
    EXPECT_EQ(receivedCount, 1);
    EXPECT_EQ(lastPayload, 123);
    EXPECT_EQ(lastSource, 7);
    EXPECT_TRUE(coordinator.GetPendingEventCount() == 0);

    // 立即事件
    eventManager.EmitImmediate<TestEvent>(0, 456);
    EXPECT_EQ(receivedCount, 2);
    EXPECT_EQ(lastPayload, 456);
}

TEST_F(ECSFixture, EventUnsubscribe) {
    auto& coordinator = Coordinator::GetInstance();
    auto& eventManager = coordinator.GetEventManager();

    int count = 0;
    eventManager.Subscribe<TestEvent>([&](EntityID, std::shared_ptr<TestEvent>) { count++; });
    eventManager.Unsubscribe<TestEvent>();

    eventManager.Emit<TestEvent>(0, 1);
    coordinator.ProcessEvents();
    EXPECT_EQ(count, 0);
}

}  // namespace
}  // namespace ECS
