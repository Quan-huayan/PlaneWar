// ConfigLoader.ixx — 集中配置加载（统一路径回退 / 统一 C API 读取 / 幂等）
// 加载项：assets.manifest → 语言包 → 场景内容（SceneContent）
// 故事（stories/questions）保持 StoryManager 自读（已知解析崩溃 bug 未根治，不迁移）
export module StarSurvivor.Game.ConfigLoader;

import std;
import Framework.Platform;

import Logger;
import Framework;
import GameFramework.UI.Text;
import Framework.ResourceManifest;
import StarSurvivor.Game.SceneContent;

export class ConfigLoader {
public:
    // 幂等集中加载：manifest → 语言包 → 场景内容；单项失败仅 LogError 继续
    static bool LoadAll() {
        bool ok = true;
        if (!LoadManifest()) ok = false;
        if (!LoadLanguagePack()) ok = false;
        if (!LoadSceneContents()) ok = false;
        return ok;
    }

private:
    // C API 读文件（fopen_s/fread，规避 MSVC fstream + import std 崩溃；与 Config.cpp/JsonParser 一致）
    static std::string ReadFileViaC(const char* path) {
        std::FILE* file = nullptr;
        if (fopen_s(&file, path, "rb") != 0 || !file) return {};
        std::string content;
        char buffer[1024];
        while (size_t n = std::fread(buffer, 1, sizeof(buffer), file)) {
            content.append(buffer, n);
        }
        std::fclose(file);
        return content;
    }

    static bool LoadManifest() {
        for (const char* path : {"assets/assets.manifest", "../assets/assets.manifest", "../../assets/assets.manifest"}) {
            std::string content = ReadFileViaC(path);
            if (!content.empty() && Framework::ResourceManifest::GetInstance().LoadFromContent(content)) {
                return true;
            }
        }
        LogError("资产清单加载失败: assets.manifest");
        return false;
    }

    static bool LoadLanguagePack() {
        for (const char* path : {"assets/lang/zh-CN.lang", "../assets/lang/zh-CN.lang", "../../assets/lang/zh-CN.lang"}) {
            std::string content = ReadFileViaC(path);
            if (!content.empty() && TextService::GetInstance().LoadLanguage(L"zh-CN", content)) {
                return true;
            }
        }
        LogError("语言包加载失败: lang/zh-CN.lang");
        return false;
    }

    static bool LoadSceneContents() {
        auto path = FileUtil::ResolveFile("assets/config/scenes/GameScene.json");
        if (path.empty()) {
            LogError("场景内容加载失败: config/scenes/GameScene.json");
            return false;
        }
        return SceneContent::GetInstance().LoadFromContent(FileUtil::ReadFileToString(path));
    }
};
