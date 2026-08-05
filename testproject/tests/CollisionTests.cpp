// 碰撞检测测试：AABB 矩形 / 圆 / 矩形圆混合 / OBB 旋转矩形
#include <memory>
#include "gtest/gtest.h"

import Utils;
import GameFramework.Components.CollisionComponent;
import GameFramework.Components.TransformComponent;

namespace {

// 碰撞体 + 其变换（observer_ptr 不拥有，测试需持有变换保证存活）
struct Box {
    CollisionComponent collider;
    std::shared_ptr<TransformComponent> transform;
};

Box MakeBox(float x, float y, float w, float h, float rotation = 0.0f) {
    Box box;
    box.collider.size = SizeF(w, h);
    box.transform = std::make_shared<TransformComponent>();
    box.transform->position = PointF(x, y);
    box.transform->rotation = rotation;
    box.collider.transform = box.transform;
    return box;
}

Box MakeCircle(float x, float y, float radius) {
    Box box;
    box.collider.shapeType = CollisionComponent::ShapeType::Circle;
    box.collider.radius = radius;
    box.transform = std::make_shared<TransformComponent>();
    box.transform->position = PointF(x, y);
    box.collider.transform = box.transform;
    return box;
}

TEST(CollisionTest, RectangleRectangleOverlap) {
    auto a = MakeBox(0, 0, 100, 100);
    auto b = MakeBox(50, 50, 100, 100);   // 部分重叠
    EXPECT_TRUE(a.collider.CheckCollision(b.collider));
    EXPECT_TRUE(b.collider.CheckCollision(a.collider));
}

TEST(CollisionTest, RectangleRectangleSeparated) {
    auto a = MakeBox(0, 0, 100, 100);
    auto b = MakeBox(200, 0, 100, 100);   // 完全分离（x 方向）
    EXPECT_FALSE(a.collider.CheckCollision(b.collider));

    auto c = MakeBox(0, 0, 100, 100);
    auto d = MakeBox(0, 200, 100, 100);   // 完全分离（y 方向）
    EXPECT_FALSE(c.collider.CheckCollision(d.collider));
}

TEST(CollisionTest, CircleCircle) {
    auto a = MakeCircle(0, 0, 50);
    auto b = MakeCircle(80, 0, 50);       // 距离 80 < 半径和 100 → 重叠
    EXPECT_TRUE(a.collider.CheckCollision(b.collider));

    auto c = MakeCircle(0, 0, 50);
    auto d = MakeCircle(120, 0, 50);      // 距离 120 > 100 → 分离
    EXPECT_FALSE(c.collider.CheckCollision(d.collider));
}

TEST(CollisionTest, RectangleCircleMixed) {
    auto rect = MakeBox(0, 0, 100, 100);
    auto circle = MakeCircle(140, 50, 50);  // 圆心在矩形右边界外 40，半径 50 → 相交
    EXPECT_TRUE(rect.collider.CheckCollision(circle.collider));

    auto farCircle = MakeCircle(300, 50, 50);  // 远离 → 分离
    EXPECT_FALSE(rect.collider.CheckCollision(farCircle.collider));
}

TEST(CollisionTest, RotatedRectangleOBB) {
    // 旋转 45° 的 20x20 方块：OBB 角点距中心约 14.14
    auto rotated = MakeBox(0, 0, 20, 20, 45.0f * 3.14159f / 180.0f);
    auto nearBox = MakeBox(10, 0, 20, 20);    // 中心距 10 < 14.14+10 → 重叠
    EXPECT_TRUE(rotated.collider.CheckCollision(nearBox.collider));

    auto farBox = MakeBox(40, 0, 20, 20);     // 中心距 40 → 分离
    EXPECT_FALSE(rotated.collider.CheckCollision(farBox.collider));
}

TEST(CollisionTest, GetWorldRectUsesTransform) {
    auto a = MakeBox(10, 20, 30, 40);
    RectF world = a.collider.GetWorldRect();
    EXPECT_FLOAT_EQ(world.left, 10.0f);
    EXPECT_FLOAT_EQ(world.top, 20.0f);
    EXPECT_FLOAT_EQ(world.right, 40.0f);
    EXPECT_FLOAT_EQ(world.bottom, 60.0f);
}

}  // namespace
