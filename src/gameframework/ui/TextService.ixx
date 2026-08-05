// TextService.ixx — UI 文本服务（语言包 / i18n）
// UI 文本统一经 T(key) 获取，消灭硬编码显示字符串；
// 语言包由具体层加载（如 game 层加载 lang/zh-CN.lang）
export module GameFramework.UI.Text;

import std;
import Framework.Platform;

// UI 文本服务（单例）
export class TextService {
public:
    static TextService& GetInstance() {
        static TextService instance;
        return instance;
    }

    // 加载语言包（文件内容为 key=value 行，UTF-8；# 开头为注释）
    bool LoadLanguage(const std::wstring& langCode, const std::string& content) {
        std::unordered_map<std::wstring, std::wstring> loaded;
        std::wistringstream stream(Utf8ToWide(content));
        std::wstring line;
        while (std::getline(stream, line)) {
            if (line.empty() || line[0] == L'#') continue;
            auto eq = line.find(L'=');
            if (eq == std::wstring::npos) continue;
            loaded[line.substr(0, eq)] = line.substr(eq + 1);
        }
        if (loaded.empty()) return false;
        strings_ = std::move(loaded);
        currentLang_ = langCode;
        return true;
    }

    // 注册/覆盖键值（供内存注册或测试）
    void RegisterString(const std::wstring& key, const std::wstring& value) {
        strings_[key] = value;
    }

    const std::wstring& GetCurrentLang() const { return currentLang_; }

    // 取文本（未找到返回键本身，便于发现缺失）
    std::wstring Get(const std::wstring& key) const {
        auto it = strings_.find(key);
        return it != strings_.end() ? it->second : key;
    }

    // 格式化取文本：{0}/{1} 占位替换
    std::wstring GetFormatted(const std::wstring& key, const std::vector<std::wstring>& args) const {
        std::wstring text = Get(key);
        for (size_t i = 0; i < args.size(); ++i) {
            std::wstring placeholder = L"{" + std::to_wstring(i) + L"}";
            size_t pos = 0;
            while ((pos = text.find(placeholder, pos)) != std::wstring::npos) {
                text.replace(pos, placeholder.size(), args[i]);
                pos += args[i].size();
            }
        }
        return text;
    }

private:
    TextService() = default;

    static std::string WideToUtf8(const std::wstring& wide) {
        if (wide.empty()) return {};
        int len = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string out(len > 0 ? len - 1 : 0, '\0');
        if (len > 0) WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, out.data(), len, nullptr, nullptr);
        return out;
    }

    static std::wstring Utf8ToWide(const std::string& utf8) {
        if (utf8.empty()) return {};
        int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
        std::wstring out(len > 0 ? len - 1 : 0, L'\0');
        if (len > 0) MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, out.data(), len);
        return out;
    }

    std::unordered_map<std::wstring, std::wstring> strings_;
    std::wstring currentLang_ = L"zh-CN";
};

// 便捷取文本函数
export inline std::wstring T(const std::wstring& key) {
    return TextService::GetInstance().Get(key);
}

export inline std::wstring TFormat(const std::wstring& key, const std::vector<std::wstring>& args) {
    return TextService::GetInstance().GetFormatted(key, args);
}
