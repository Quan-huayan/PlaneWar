// TextService 测试：语言包加载 / 键值获取 / 占位符格式化 / 缺失键回退
#include <string>
#include <vector>
#include "gtest/gtest.h"

import GameFramework.UI.Text;

namespace {

TEST(TextServiceTest, MissingKeyReturnsKeyItself) {
    auto& service = TextService::GetInstance();
    // 未注册键回退为键本身（便于发现缺失）
    EXPECT_EQ(service.Get(L"NOT_EXISTING_KEY"), L"NOT_EXISTING_KEY");
}

TEST(TextServiceTest, RegisterAndGet) {
    auto& service = TextService::GetInstance();
    service.RegisterString(L"TEST.Greeting", L"Hello");
    EXPECT_EQ(service.Get(L"TEST.Greeting"), L"Hello");
}

TEST(TextServiceTest, FormatPlaceholders) {
    auto& service = TextService::GetInstance();
    service.RegisterString(L"TEST.Score", L"Score: {0}");
    EXPECT_EQ(service.GetFormatted(L"TEST.Score", {L"123"}), L"Score: 123");

    service.RegisterString(L"TEST.Time", L"Time: {0}:{1}");
    EXPECT_EQ(service.GetFormatted(L"TEST.Time", {L"1", L"05"}), L"Time: 1:05");

    // 多个相同占位符
    service.RegisterString(L"TEST.Pair", L"{0}-{0}");
    EXPECT_EQ(service.GetFormatted(L"TEST.Pair", {L"x"}), L"x-x");
}

TEST(TextServiceTest, LoadLanguageContent) {
    auto& service = TextService::GetInstance();
    // 模拟 lang 文件内容（UTF-8 中文）
    std::string content = "# 注释行\nHUD.Score=分数: {0}\nHUD.Health=生命: {0}/{1}\n\n";
    EXPECT_TRUE(service.LoadLanguage(L"zh-CN", content));
    EXPECT_EQ(service.GetCurrentLang(), L"zh-CN");
    EXPECT_EQ(service.Get(L"HUD.Score"), L"分数: {0}");
    EXPECT_EQ(service.GetFormatted(L"HUD.Health", {L"80", L"100"}), L"生命: 80/100");
}

TEST(TextServiceTest, EmptyContentFails) {
    auto& service = TextService::GetInstance();
    EXPECT_FALSE(service.LoadLanguage(L"xx", ""));
}

}  // namespace
