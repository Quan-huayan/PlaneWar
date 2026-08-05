// FileUtil.ixx — 统一文件读取与路径解析（Framework 层）
// 合并原三处 C API 读取实现（ReadFileViaC fread / Config.cpp fopen+fgets / JsonParser::ReadFile）
// 无 fstream（MSVC preview + import std + /ZW:nostdlib 下 fstream 读取崩溃，见 docs/fstream bug.md）
module;

#include <windows.h>

export module Framework.FileUtil;

import std;
import Framework.Platform;

export namespace FileUtil {

// 读取整个文件（fopen_s "rb" + fread）；失败返回空串
inline std::string ReadFileToString(const std::string& path) {
    std::FILE* file = nullptr;
    if (fopen_s(&file, path.c_str(), "rb") != 0 || !file) return {};
    std::string content;
    char buffer[4096];
    while (size_t n = std::fread(buffer, 1, sizeof(buffer), file)) {
        content.append(buffer, n);
    }
    std::fclose(file);
    return content;
}

// 按行读取（fopen_s "r" + fgets，去行尾 \r\n）；失败返回空
inline std::vector<std::string> ReadFileLines(const std::string& path) {
    std::vector<std::string> lines;
    std::FILE* file = nullptr;
    if (fopen_s(&file, path.c_str(), "r") != 0 || !file) return lines;
    char buffer[4096];
    while (std::fgets(buffer, sizeof(buffer), file)) {
        std::string line(buffer);
        if (!line.empty() && line.back() == '\n') line.pop_back();
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(std::move(line));
    }
    std::fclose(file);
    return lines;
}

// exe 所在目录（GetModuleFileNameW → UTF-8）；失败返回空串
inline std::string GetExecutableDirectory() {
    wchar_t buffer[MAX_PATH];
    DWORD len = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return {};
    std::wstring path(buffer, len);
    auto slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return {};
    std::wstring dir = path.substr(0, slash);
    int size = WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), (int)dir.size(), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string utf8(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), (int)dir.size(), utf8.data(), size, nullptr, nullptr);
    return utf8;
}

// 文件存在性（C API）
inline bool FileExists(const std::string& path) {
    std::FILE* file = nullptr;
    if (fopen_s(&file, path.c_str(), "rb") != 0 || !file) return false;
    std::fclose(file);
    return true;
}

// 统一回退链：{exeDir/relative, relative, ../relative, ../../relative}
// exe 目录为空时与旧 CWD 行为一致（只多一次 exe 旁查找机会）
inline std::string ResolveFile(const std::string& relative) {
    auto exeDir = GetExecutableDirectory();
    std::vector<std::string> candidates;
    if (!exeDir.empty()) candidates.push_back(exeDir + "/" + relative);
    candidates.push_back(relative);
    candidates.push_back("../" + relative);
    candidates.push_back("../../" + relative);
    for (auto const& c : candidates) {
        if (FileExists(c)) return c;
    }
    return {};
}

} // namespace FileUtil
