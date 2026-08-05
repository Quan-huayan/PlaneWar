// Framework.FileUtil 测试：C API 读取 / 行读取 / 存在性 / 回退链（临时文件用 fopen/fwrite，禁 fstream）
#include <string>
#include <vector>
#include <cstdio>
#include "gtest/gtest.h"

import std;
import Framework.FileUtil;

namespace {

// 临时文件（测试 CWD 下创建/清理；C API 遵守 fstream 禁令）
const char* kTmpFile = "fileutil_test_tmp.txt";

void WriteTmpFile(const std::string& content) {
    std::FILE* file = nullptr; if (fopen_s(&file, kTmpFile, "wb") != 0) file = nullptr;
    ASSERT_NE(file, nullptr);
    std::fwrite(content.data(), 1, content.size(), file);
    std::fclose(file);
}

void RemoveTmpFile() {
    std::remove(kTmpFile);
}

TEST(FileUtilTest, ReadFileToStringRoundTrip) {
    WriteTmpFile("hello\nworld");
    EXPECT_EQ(FileUtil::ReadFileToString(kTmpFile), "hello\nworld");
    RemoveTmpFile();
}

TEST(FileUtilTest, ReadFileToStringMissingReturnsEmpty) {
    EXPECT_EQ(FileUtil::ReadFileToString("fileutil_no_such_file.txt"), "");
}

TEST(FileUtilTest, ReadFileLinesStripsNewlines) {
    WriteTmpFile("a=1\r\nb=2\nc=3");
    auto lines = FileUtil::ReadFileLines(kTmpFile);
    ASSERT_EQ(lines.size(), 3u);
    EXPECT_EQ(lines[0], "a=1");
    EXPECT_EQ(lines[1], "b=2");
    EXPECT_EQ(lines[2], "c=3");
    RemoveTmpFile();
}

TEST(FileUtilTest, FileExists) {
    WriteTmpFile("x");
    EXPECT_TRUE(FileUtil::FileExists(kTmpFile));
    EXPECT_FALSE(FileUtil::FileExists("fileutil_no_such_file.txt"));
    RemoveTmpFile();
}

TEST(FileUtilTest, ResolveFileFindsCwdRelative) {
    WriteTmpFile("x");
    // 回退链第一项是 exeDir/relative——CWD 下创建的文件经第 2 项命中
    EXPECT_EQ(FileUtil::ResolveFile(kTmpFile), std::string(kTmpFile));
    RemoveTmpFile();
    EXPECT_EQ(FileUtil::ResolveFile("fileutil_no_such_file.txt"), "");
}

TEST(FileUtilTest, GetExecutableDirectoryNonEmpty) {
    auto dir = FileUtil::GetExecutableDirectory();
    ASSERT_FALSE(dir.empty());
    EXPECT_NE(dir.find("Debug"), std::string::npos);   // 测试 exe 在 bin/Debug
}

} // namespace
