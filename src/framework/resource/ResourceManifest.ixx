// ResourceManifest.ixx — 资产清单（ID = FNV-1a hash → 路径）
// 路径从清单文件运行时加载（assets.manifest），代码零路径硬编码
module;

export module Framework.ResourceManifest;
import std;

import Utils;

namespace Framework {
    // 资源类型枚举
    export enum class ResourceCategory {
        UI,
        Character,
        Background,
        Sound,
        Music,
        Font
    };

    // 资源信息结构体
    struct ResourceInfo {
        std::string path;
        ResourceCategory category;
    };

    // 类别字符串 → 枚举（未知类别回退 Background）
    inline ResourceCategory ParseResourceCategory(const std::string& name) {
        if (name == "UI") return ResourceCategory::UI;
        if (name == "Character") return ResourceCategory::Character;
        if (name == "Background") return ResourceCategory::Background;
        if (name == "Sound") return ResourceCategory::Sound;
        if (name == "Music") return ResourceCategory::Music;
        if (name == "Font") return ResourceCategory::Font;
        return ResourceCategory::Background;
    }

    // 资源清单类
    export class ResourceManifest {
    public:
        static ResourceManifest& GetInstance() {
            static ResourceManifest instance;
            return instance;
        }

        // 从清单文件内容加载（name=path[|Category] 行；# 注释；ID 经 HashFnv1a 数值化）
        // 类别后缀可选：缺省 Background，向后兼容旧格式
        bool LoadFromContent(const std::string& content) {
            std::unordered_map<AssetId, ResourceInfo> loaded;
            std::istringstream stream(content);
            std::string line;
            while (std::getline(stream, line)) {
                if (line.empty() || line[0] == '#') continue;
                auto eq = line.find('=');
                if (eq == std::string::npos) continue;
                std::string name = line.substr(0, eq);
                std::string path = line.substr(eq + 1);
                ResourceCategory category = ResourceCategory::Background;
                auto bar = path.rfind('|');
                if (bar != std::string::npos) {
                    category = ParseResourceCategory(path.substr(bar + 1));
                    path = path.substr(0, bar);
                }
                loaded[HashFnv1a(name.c_str())] = { path, category };
            }
            if (loaded.empty()) return false;
            resources = std::move(loaded);
            return true;
        }

        // 添加资源到清单（内存注册，供测试/动态注册）
        void AddResource(AssetId id, const std::string& path, ResourceCategory category) {
            resources[id] = { path, category };
        }

        // 获取资源路径
        std::string GetResourcePath(AssetId id) const {
            auto it = resources.find(id);
            if (it != resources.end()) {
                return it->second.path;
            }
            return {};
        }

        // 获取资源类别（未注册回退 Background）
        ResourceCategory GetResourceCategory(AssetId id) const {
            auto it = resources.find(id);
            if (it != resources.end()) {
                return it->second.category;
            }
            return ResourceCategory::Background;
        }

    private:
        std::unordered_map<AssetId, ResourceInfo> resources;
    };
}
