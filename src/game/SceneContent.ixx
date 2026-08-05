// SceneContent.ixx — 场景内容配置（config/scenes/<SceneName>.json）
// 每个场景一份内容子树：player（Prefab 引用）/ spawn（权重/波次/Boss）等
// 生成系统按当前场景名查询——同一种敌人/数值在不同场景可有不同配置
export module StarSurvivor.Game.SceneContent;

import std;

import Logger;
import Framework;

export class SceneContent {
public:
    static SceneContent& GetInstance() {
        static SceneContent instance;
        return instance;
    }

    // 从 JSON 内容加载（根 = 场景名 → 配置子树）；失败保留旧内容
    bool LoadFromContent(const std::string& json) {
        auto parsed = Json::JsonValue::Parse(json);
        if (parsed.IsNull()) {
            LogError("SceneContent 解析失败");
            return false;
        }
        root_ = std::move(parsed);
        return true;
    }

    // 场景配置（缺省返回静态空对象）
    const Json::JsonValue& GetScene(const std::string& sceneName) const {
        static const Json::JsonValue s_empty;
        return root_.IsObject() ? root_.Get(sceneName) : s_empty;
    }
    const Json::JsonValue& GetPlayer(const std::string& sceneName) const {
        return GetScene(sceneName).Get("player");
    }
    const Json::JsonValue& GetSpawn(const std::string& sceneName) const {
        return GetScene(sceneName).Get("spawn");
    }

private:
    SceneContent() = default;
    Json::JsonValue root_;
};
