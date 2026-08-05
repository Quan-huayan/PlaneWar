// 数学工具与 observer_ptr 测试
#include <memory>
#include "gtest/gtest.h"

import Utils;
// gtest 头文件包含在下方（gtest 非模块）

namespace {

TEST(MathTest, Vector2Operators) {
    Vector2 a(1, 2);
    Vector2 b(3, 4);
    EXPECT_EQ((a + b).x, 4.0f);
    EXPECT_EQ((a + b).y, 6.0f);
    EXPECT_EQ((b - a).x, 2.0f);
    EXPECT_EQ((a * 2).y, 4.0f);
}

TEST(MathTest, Vector2LengthNormalize) {
    Vector2 v(3, 4);
    EXPECT_FLOAT_EQ(v.Length(), 5.0f);
    auto n = v.Normalize();
    EXPECT_FLOAT_EQ(n.x, 0.6f);
    EXPECT_FLOAT_EQ(n.y, 0.8f);
    // 零向量归一化不崩溃
    Vector2 zero(0, 0);
    auto z = zero.Normalize();
    EXPECT_FLOAT_EQ(z.x, 0.0f);
}

TEST(MathTest, PointFOperators) {
    PointF a(1, 2);
    PointF b(10, 20);
    EXPECT_EQ((a + b).x, 11.0f);
    EXPECT_EQ((b - a).y, 18.0f);
    EXPECT_FLOAT_EQ(a.Dot(b), 1 * 10.0f + 2 * 20.0f);
    a += b;
    EXPECT_EQ(a.x, 11.0f);
}

TEST(MathTest, RectFBasics) {
    RectF r(10, 20, 110, 220);
    EXPECT_FLOAT_EQ(r.Width(), 100.0f);
    EXPECT_FLOAT_EQ(r.Height(), 200.0f);
    EXPECT_TRUE(r.Contains(50, 100));
    EXPECT_FALSE(r.Contains(5, 100));
    EXPECT_FALSE(r.Contains(50, 300));
}

TEST(MathTest, ColorFFromRGBAndHex) {
    auto c = ColorF::FromRGB(255, 0, 0);
    EXPECT_FLOAT_EQ(c.r, 1.0f);
    EXPECT_FLOAT_EQ(c.g, 0.0f);
    EXPECT_FLOAT_EQ(c.a, 1.0f);

    auto hex = ColorF::FromHex("#336699");
    EXPECT_FLOAT_EQ(hex.r, 0x33 / 255.0f);
    EXPECT_FLOAT_EQ(hex.g, 0x66 / 255.0f);
    EXPECT_FLOAT_EQ(hex.b, 0x99 / 255.0f);

    // 往返转换
    auto back = ColorF::FromHex(c.ToHex());
    EXPECT_FLOAT_EQ(back.r, 1.0f);
    EXPECT_FLOAT_EQ(back.g, 0.0f);
}

TEST(MathTest, ColorFOpacity) {
    ColorF c(1, 1, 1, 1);
    auto half = c.Opacity(0.5f);
    EXPECT_FLOAT_EQ(half.a, 0.5f);
}

TEST(MathTest, ObserverPtrBasics) {
    int value = 10;
    observer_ptr<int> p(&value);
    EXPECT_TRUE(p);
    EXPECT_EQ(*p, 10);
    EXPECT_EQ(p.get(), &value);

    observer_ptr<int> empty;
    EXPECT_FALSE(empty);
    EXPECT_EQ(empty, nullptr);

    // 从 shared_ptr 观察
    auto sp = std::make_shared<int>(99);
    observer_ptr<int> q = sp;
    EXPECT_EQ(*q, 99);

    // reset
    p.reset();
    EXPECT_FALSE(p);
}

}  // namespace
