// ResourceManifest.ixx
module;

#include "pch.h"

export module Framework:ResourceManifest;
import <string>;
import <unordered_map>;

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

    // 资源清单类
    export class ResourceManifest {
    public:
        static ResourceManifest& GetInstance() {
            static ResourceManifest instance;
            return instance;
        }

        // 初始化资源清单
        void Initialize() {
            // 背景资源
            AddResource("StoryBackground", "assets/story_background.png", ResourceCategory::Background);
            
            // 角色资源
            AddResource("CharacterMysterious", "assets/character_mysterious.png", ResourceCategory::Character);
            AddResource("CharacterSage", "assets/character_sage.png", ResourceCategory::Character);
            AddResource("CharacterElemental", "assets/character_elemental.png", ResourceCategory::Character);
            
            // UI资源
            AddResource("StoryChoiceBg", "assets/story_choice_bg.png", ResourceCategory::UI);
            AddResource("QuestionBg", "assets/question_bg.png", ResourceCategory::UI);
        }

        // 添加资源到清单
        void AddResource(const std::string& id, const std::string& path, ResourceCategory category) {
            resources[id] = { path, category };
        }

        // 获取资源路径
        std::string GetResourcePath(const std::string& id) const {
            auto it = resources.find(id);
            if (it != resources.end()) {
                return it->second.path;
            }
            return "";
        }

        // 获取所有资源
        const std::unordered_map<std::string, ResourceInfo>& GetAllResources() const {
            return resources;
        }

    private:
        ResourceManifest() {
            Initialize();
        }

        std::unordered_map<std::string, ResourceInfo> resources;
    };

    // 便捷函数：获取资源路径
    export std::string GetResourcePath(const std::string& id) {
        return ResourceManifest::GetInstance().GetResourcePath(id);
    }
}