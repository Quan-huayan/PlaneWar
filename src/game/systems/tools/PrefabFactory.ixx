// PrefabFactory.ixx — 数据驱动实体装配（仿 Unity Prefab）
// Prefab = JSON 资产（config/prefabs/<name>.prefab.json）：组件清单 + 属性
// 装配 = 按组件清单 AddComponent<T> + component->Deserialize(组件JSON)（JSON 即组件序列化格式）
// 位置/数值/外观全部来自 Prefab 数据，工厂零硬编码
export module StarSurvivor.Systems.Tools.PrefabFactory;

import std;

import Logger;
import Framework;
import GameFramework.Scene;
import GameFramework.GameObject;
import GameFramework.Components.SpriteComponent;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.PhysicsComponent;
import GameFramework.Components.CollisionComponent;
import GameFramework.Components.ScriptComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.BulletComponent;
import StarSurvivor.Components.MissileComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PickupComponent;
import StarSurvivor.Components.ExplosionComponent;
import StarSurvivor.Components.TrackBulletComponent;

export class PrefabFactory {
public:
    // 从 Prefab 数据装配实体（创建基座 + 逐组件 Deserialize + 设置位置）
    static GameObject Instantiate(Scene* scene, const std::string& prefabName, float x, float y) {
        static bool registered = (RegisterAllComponents(), true);
        auto& prefab = LoadPrefab(prefabName);
        if (prefab.IsNull()) {
            LogError("Prefab 加载失败: " + prefabName);
            return {};
        }

        GameObject obj = scene->CreateGameObject(prefabName);
        auto& components = prefab.Get("components");
        for (size_t i = 0; i < components.Size(); ++i) {
            auto& compJson = components.Get(i);
            auto& type = compJson.Get("type");
            if (!type.IsString()) continue;
            auto it = Registry().find(type.AsString());
            if (it == Registry().end()) {
                LogError("未知 Prefab 组件类型: " + type.AsString() + "（Prefab: " + prefabName + "）");
                continue;
            }
            it->second(obj, compJson);
        }

        if (auto transform = obj.GetComponent<TransformComponent>()) {
            transform->SetPosition(PointF(x, y));
        }

        // 脚本组件挂接 entity 引用并启动（等价 AddScriptComponent 语义：
        // ScriptComponent::GetComponent 依赖 entity；Start 需在所有组件装配完成后执行）
        auto scripts = ECS::GetCoordinator().GetAllDerivedComponents<ScriptComponent>(obj.GetID());
        for (auto& script : scripts) {
            script->entity = ECS::GetCoordinator().GetEntity(obj.GetID());
            script->StartOnce();
        }
        return obj;
    }

    // 组件类型注册：type 字符串 → 装配（AddComponent<T> + Deserialize）
    template<typename T>
    static void Register(const char* typeName) {
        Registry()[typeName] = [](GameObject& obj, const Json::JsonValue& j) {
            auto comp = obj.AddComponent<T>();
            comp->Deserialize(j);
        };
    }

private:
    using Instantiator = std::function<void(GameObject&, const Json::JsonValue&)>;

    static std::unordered_map<std::string, Instantiator>& Registry() {
        static std::unordered_map<std::string, Instantiator> registry;
        return registry;
    }

    // Prefab 缓存：首次 Instantiate 时从 config/prefabs/<name>.prefab.json 加载
    static const Json::JsonValue& LoadPrefab(const std::string& prefabName) {
        static std::unordered_map<std::string, Json::JsonValue> cache;
        auto it = cache.find(prefabName);
        if (it != cache.end()) return it->second;
        std::string path = FileUtil::ResolveFile("assets/config/prefabs/" + prefabName + ".prefab.json");
        if (path.empty()) {
            LogError("Prefab 文件不存在: config/prefabs/" + prefabName + ".prefab.json");
            static const Json::JsonValue s_null;
            cache[prefabName] = s_null;
            return cache[prefabName];
        }
        auto content = FileUtil::ReadFileToString(path);
        cache[prefabName] = Json::JsonValue::Parse(content);
        if (cache[prefabName].IsNull()) {
            LogError("Prefab 解析失败: " + path);
        }
        return cache[prefabName];
    }

    // 全部组件类型注册（懒注册：首次 Instantiate 时执行一次）
    static void RegisterAllComponents() {
        Register<SpriteComponent>("Sprite");
        Register<TransformComponent>("Transform");
        Register<PhysicsComponent>("Physics");
        Register<CollisionComponent>("Collision");
        Register<PropertyComponent>("Property");
        Register<WeaponComponent>("Weapon");
        Register<BulletComponent>("Bullet");
        Register<MissileComponent>("Missile");
        Register<EnemyComponent>("EnemyScript");
        Register<PlayerShipComponent>("PlayerShip");
        Register<PickupComponent>("Pickup");
        Register<ExplosionComponent>("Explosion");
        Register<TrackBulletComponent>("TrackBullet");
    }
};
