// Framework.Json 测试：值树 / 解析 / 生成往返 / 畸形输入
#include <string>
#include "gtest/gtest.h"

import std;
import Framework.Json;

using namespace Json;

namespace {

TEST(JsonTest, ParseNestedObjectAndArray) {
    auto v = JsonValue::Parse(R"({"enemy":{"Scout":{"color":"100,200,100","width":32}},"list":[1,2.5,-3,"x",true,null]})");
    ASSERT_TRUE(v.IsObject());
    EXPECT_TRUE(v.Get("enemy").IsObject());
    EXPECT_EQ(v.Get("enemy").Get("Scout").Get("color").AsString(), "100,200,100");
    EXPECT_EQ(v.Get("enemy").Get("Scout").Get("width").AsNumber(), 32.0);
    auto list = v.Get("list");
    ASSERT_TRUE(list.IsArray());
    ASSERT_EQ(list.Size(), 6u);
    EXPECT_EQ(list.Get(0).AsNumber(), 1.0);
    EXPECT_EQ(list.Get(1).AsNumber(), 2.5);
    EXPECT_EQ(list.Get(2).AsNumber(), -3.0);
    EXPECT_EQ(list.Get(3).AsString(), "x");
    EXPECT_TRUE(list.Get(4).IsBool());
    EXPECT_TRUE(list.Get(4).AsBool());
    EXPECT_TRUE(list.Get(5).IsNull());
}

TEST(JsonTest, StringEscapes) {
    auto v = JsonValue::Parse(R"({"a":"line\nquote\"back\\slash中"})");
    ASSERT_TRUE(v.IsObject());
    EXPECT_EQ(v.Get("a").AsString(), "line\nquote\"back\\slash中");
}

TEST(JsonTest, Numbers) {
    auto a0 = JsonValue::Parse(R"([0])");
    EXPECT_TRUE(a0.IsArray());
    auto a1 = JsonValue::Parse(R"([0, -0.5])");
    EXPECT_TRUE(a1.IsArray());
    auto a2 = JsonValue::Parse(R"([0, -0.5, 1e3])");
    EXPECT_TRUE(a2.IsArray());
    auto v = JsonValue::Parse(R"([0, -0.5, 1e3, 2.5E-2])");
    ASSERT_TRUE(v.IsArray());
    EXPECT_EQ(v.Get(0).AsNumber(), 0.0);
    EXPECT_EQ(v.Get(1).AsNumber(), -0.5);
    EXPECT_EQ(v.Get(2).AsNumber(), 1000.0);
    EXPECT_EQ(v.Get(3).AsNumber(), 0.025);
}

TEST(JsonTest, MissingKeyAndTypeMismatchReturnDefaults) {
    auto v = JsonValue::Parse(R"({"num":5})");
    ASSERT_TRUE(v.IsObject());
    EXPECT_TRUE(v.Get("missing").IsNull());
    EXPECT_EQ(v.Get("missing").AsNumber(), 0.0);
    EXPECT_EQ(v.Get("missing").AsString(), "");
    EXPECT_EQ(v.Get("num").AsString(), "");      // 数字当字符串读 → 空
    EXPECT_EQ(v.Get("num").AsBool(), false);
}

TEST(JsonTest, MalformedInputReturnsNull) {
    EXPECT_TRUE(JsonValue::Parse("").IsNull());
    EXPECT_TRUE(JsonValue::Parse("{").IsNull());
    EXPECT_TRUE(JsonValue::Parse("{\"a\":}").IsNull());
    EXPECT_TRUE(JsonValue::Parse("[1,2").IsNull());
    EXPECT_TRUE(JsonValue::Parse("{\"a\":1} trailing").IsNull());
    EXPECT_TRUE(JsonValue::Parse("notjson").IsNull());
}

TEST(JsonTest, StringifyRoundTrip) {
    auto v = JsonValue::Parse(R"({"a":1,"b":[true,null,"x"],"c":{"d":2.5}})");
    auto s = JsonValue::Stringify(v);
    EXPECT_EQ(s, R"({"a":1,"b":[true,null,"x"],"c":{"d":2.5}})");
    auto v2 = JsonValue::Parse(s);
    EXPECT_EQ(JsonValue::Stringify(v2), s);   // 二次解析 → 生成结果不变（稳定）
}

TEST(JsonTest, StringifyBuildsFromFactories) {
    auto obj = JsonValue::MakeObject();
    obj.Set("name", JsonValue::MakeString("Test"));
    obj.Set("hp", JsonValue::MakeNumber(30));
    obj.Set("ok", JsonValue::MakeBool(true));
    auto arr = JsonValue::MakeArray();
    arr.PushBack(JsonValue::MakeNumber(1));
    arr.PushBack(JsonValue::MakeNumber(2));
    obj.Set("list", std::move(arr));
    EXPECT_EQ(JsonValue::Stringify(obj), R"({"name":"Test","hp":30,"ok":true,"list":[1,2]})");
}

TEST(JsonTest, ForEachObjectPreservesOrder) {
    auto v = JsonValue::Parse(R"({"z":1,"a":2,"m":3})");
    std::string order;
    v.ForEachObject([&](const std::string& key, const JsonValue&) { order += key; });
    EXPECT_EQ(order, "zam");
}

TEST(JsonTest, Utf8SurrogatePair) {
    auto v = JsonValue::Parse(R"("😀")");
    ASSERT_TRUE(v.IsString());
    // 😀 = F0 9F 98 80
    std::string expected = {(char)0xF0, (char)0x9F, (char)0x98, (char)0x80};
    EXPECT_EQ(v.AsString(), expected);
}

} // namespace
