// UI 状态机测试：合法迁移 / 非法迁移拒绝 / 可见集 / Refresh 重放
#include <string>
#include <vector>
#include <algorithm>
#include "gtest/gtest.h"

import GameFramework.UI.UIStateMachine;

namespace {

TEST(UIStateMachineTest, InitialStateEnteredDirectly) {
    UIStateMachine machine;
    EXPECT_EQ(machine.GetState(), UIStateMachine::InvalidState);
    EXPECT_TRUE(machine.TransitionTo(3));  // 初始状态直接进入
    EXPECT_EQ(machine.GetState(), 3);
}

TEST(UIStateMachineTest, LegalTransitionAccepted) {
    UIStateMachine machine;
    machine.AddTransition(1, 2);
    machine.AddTransition(2, 3);
    EXPECT_TRUE(machine.TransitionTo(1));
    EXPECT_TRUE(machine.TransitionTo(2));
    EXPECT_TRUE(machine.TransitionTo(3));
    EXPECT_EQ(machine.GetState(), 3);
}

TEST(UIStateMachineTest, IllegalTransitionRejected) {
    UIStateMachine machine;
    machine.AddTransition(1, 2);
    machine.TransitionTo(1);
    // 3 不在 1 的迁移表中 → 拒绝且状态不变
    EXPECT_FALSE(machine.TransitionTo(3));
    EXPECT_EQ(machine.GetState(), 1);
    // 合法迁移仍可用
    EXPECT_TRUE(machine.TransitionTo(2));
    // 状态 2 未注册任何迁移 → 无法离开
    EXPECT_FALSE(machine.TransitionTo(1));
    EXPECT_EQ(machine.GetState(), 2);
}

TEST(UIStateMachineTest, ComputeVisibleSetPerState) {
    UIStateMachine machine;
    machine.AddTransition(1, 2);
    machine.SetViewVisibility(1, "HUD", true);
    machine.SetViewVisibility(1, "Pause", false);
    machine.SetViewVisibility(2, "Pause", true);

    machine.TransitionTo(1);
    auto visible1 = machine.ComputeVisibleSet();
    EXPECT_EQ(visible1.size(), 1);
    EXPECT_NE(std::find(visible1.begin(), visible1.end(), "HUD"), visible1.end());
    EXPECT_EQ(std::find(visible1.begin(), visible1.end(), "Pause"), visible1.end());

    machine.TransitionTo(2);
    auto visible2 = machine.ComputeVisibleSet();
    EXPECT_EQ(visible2.size(), 1);
    EXPECT_NE(std::find(visible2.begin(), visible2.end(), "Pause"), visible2.end());
}

TEST(UIStateMachineTest, UnconfiguredStateHasEmptyVisibleSet) {
    UIStateMachine machine;
    machine.AddTransition(1, 9);
    machine.TransitionTo(1);
    machine.TransitionTo(9);
    EXPECT_TRUE(machine.ComputeVisibleSet().empty());
}

TEST(UIStateMachineTest, RefreshReplaysVisibleSet) {
    UIStateMachine machine;
    machine.AddTransition(1, 2);
    machine.SetViewVisibility(2, "GameOver", true);
    machine.TransitionTo(1);
    machine.TransitionTo(2);

    std::vector<std::string> applied;
    machine.Refresh([&applied](const std::vector<std::string>& visible) {
        applied = visible;
    });
    ASSERT_EQ(applied.size(), 1);
    EXPECT_EQ(applied[0], "GameOver");
}

}  // namespace
