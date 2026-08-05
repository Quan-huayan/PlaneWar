// ECSFramework.ixx
module;

#ifdef COMPONENT_LOG
#define COMPONENT_LogTrace(msg) LogTrace(msg)
#else
#define COMPONENT_LogTrace(msg)
#endif

export module Framework.ECS:Component;

import std;
import Logger;
import Framework.Json;
import :Types;

namespace ECS
{

// ==================== 组件系统 ====================

// 组件类型 ID 计数器（模板静态分配：每组件类型唯一 ID，无 typeid map）
// 模块内 inline 变量：COMDAT 合并为单一实体（Component2 实验已验证该形态）
inline ComponentTypeID g_nextComponentTypeID = 0;

// 组件签名（用于实体查询）
export using ComponentSignature = std::bitset<MAX_COMPONENTS>;

// 组件类型 ID：模板静态分配（首次调用即分配，重复调用返回同一 ID）
export template<typename T>
ComponentTypeID GetComponentTypeID() {
    static ComponentTypeID id = g_nextComponentTypeID++;
    return id;
}

// 组件基类
export class Component {
public:
    virtual ~Component() = default;
    virtual std::string GetName() const { return "Component"; }
    // JSON 序列化：Prefab 装配（Deserialize）与存档/导出（Serialize）的通用通道
    virtual void Serialize(Json::JsonValue& out) const {}
    virtual void Deserialize(const Json::JsonValue& in) {}

    // 身份贡献钩子：框架基类重写一次贡献自己的位（如 ScriptComponent 贡献脚本位）
    virtual void AppendIdentityBits(ComponentSignature& sig) const {}

    // Deducing this：经派生对象调用，Self 推导为最派生组件类型
    // 身份签名 = 叶类型位 ∪ 虚链收集的基类贡献位
    template<typename Self>
    ComponentSignature MakeIdentitySignature(this Self const& self) {
        ComponentSignature sig;
        sig.set(GetComponentTypeID<Self>());
        self.AppendIdentityBits(sig);
        return sig;
    }

protected:
    EntityID entityID = INVALID_ENTITY_ID;
    
    friend class Entity;
    friend class ComponentManager;
    template<std::derived_from<Component> T> friend class ComponentArray;
};

// 组件包装器（用于类型擦除）
export class ComponentWrapper {
public:
    ComponentWrapper() = default;

    template<std::derived_from<Component> T>
    ComponentWrapper(std::shared_ptr<T> component)
        : component(component), typeIndex(typeid(T)) {}

    template<std::derived_from<Component> T>
    std::shared_ptr<T> Get() const {
        return std::static_pointer_cast<T>(component);
    }

    bool IsValid() const { return component != nullptr; }
    std::type_index GetTypeIndex() const { return typeIndex; }

private:
    std::shared_ptr<Component> component;
    std::type_index typeIndex = typeid(void);
};

// 组件类型的身份签名（每类型一次备忘）：叶类型位 + 虚链基类贡献位
// 要求 T 默认可构造（AddComponent 本就要求）；依赖 Component::MakeIdentitySignature
export template<typename T>
ComponentSignature GetComponentTypeSignature() {
    static ComponentSignature sig = T{}.MakeIdentitySignature();
    return sig;
}

// 组件数组接口
export class IComponentArray {
public:
    virtual ~IComponentArray() = default;
    virtual void EntityDestroyed(EntityID entity) = 0;
    virtual bool HasData(EntityID entity) = 0;
    virtual std::shared_ptr<Component> GetAbstractData(EntityID entity) = 0;
    // 本数组组件类型的身份签名（叶位 + 基类贡献位）
    virtual ComponentSignature GetTypeSignature() const { return {}; }
};

// 类型化组件数组
export template<std::derived_from<Component> T>
class ComponentArray : public IComponentArray {
public:
    void InsertData(EntityID entity, std::shared_ptr<T> component) {
        std::scoped_lock<std::recursive_mutex> lock(arrayMutex);
        
        if (entityToIndexMap.find(entity) != entityToIndexMap.end()) {
            return;
        }
        
        size_t newIndex = size;
        entityToIndexMap[entity] = newIndex;
        indexToEntityMap[newIndex] = entity;
        components[newIndex] = component;
        component->entityID = entity;
        size++;
    }
    
    void RemoveData(EntityID entity) {
        std::scoped_lock<std::recursive_mutex> lock(arrayMutex);
        
        if (entityToIndexMap.find(entity) == entityToIndexMap.end()) {
            return;
        }
        
        size_t indexOfRemovedEntity = entityToIndexMap[entity];
        size_t indexOfLastElement = size - 1;
        
        // 移动最后一个元素到被删除元素的位置
        components[indexOfRemovedEntity] = components[indexOfLastElement];
        
        EntityID entityOfLastElement = indexToEntityMap[indexOfLastElement];
        entityToIndexMap[entityOfLastElement] = indexOfRemovedEntity;
        indexToEntityMap[indexOfRemovedEntity] = entityOfLastElement;
        
        entityToIndexMap.erase(entity);
        indexToEntityMap.erase(indexOfLastElement);
        
        size--;
    }

    std::shared_ptr<Component> GetAbstractData(EntityID entity) override {
        std::scoped_lock<std::recursive_mutex> lock(arrayMutex);
        
        if (entityToIndexMap.find(entity) == entityToIndexMap.end()) {
            return nullptr;
        }
        
        return components[entityToIndexMap[entity]];
    }
    
    std::shared_ptr<T> GetData(EntityID entity) {
        std::scoped_lock<std::recursive_mutex> lock(arrayMutex);
        
        if (entityToIndexMap.find(entity) == entityToIndexMap.end()) {
            return nullptr;
        }
        
        return components[entityToIndexMap[entity]];
    }
    
    bool HasData(EntityID entity) override {
        std::scoped_lock<std::recursive_mutex> lock(arrayMutex);
        return entityToIndexMap.find(entity) != entityToIndexMap.end();
    }

    void EntityDestroyed(EntityID entity) override {
        RemoveData(entity);
    }

    ComponentSignature GetTypeSignature() const override {
        return GetComponentTypeSignature<T>();
    }

    const std::type_index typeIndex = typeid(T);
    
private:
    std::array<std::shared_ptr<T>, MAX_ENTITIES> components;
    std::unordered_map<EntityID, size_t> entityToIndexMap;
    std::unordered_map<size_t, EntityID> indexToEntityMap;
    size_t size = 0;
    mutable std::recursive_mutex arrayMutex;
};

// 组件管理器
export class ComponentManager {
public:
    template<std::derived_from<Component> T>
    ComponentTypeID RegisterComponent() {
        // 行为保持：注册即分配 ID + 建数组（ID 分配顺序 = 注册顺序，与旧 typeid 机制逐位一致）
        ComponentTypeID newID = GetComponentTypeID<T>();
        GetComponentArray<T>();
        LogTrace("组件已注册: " + std::string(typeid(T).name()));
        return newID;
    }

    template<std::derived_from<Component> T>
    ComponentTypeID GetComponentType() {
        return GetComponentTypeID<T>();
    }

    template<std::derived_from<Component> T>
    std::shared_ptr<T> AddComponent(EntityID entity, std::shared_ptr<T> component) {
        if (!component) {
            LogError("尝试添加空组件");
            return nullptr;
        }
        
        if (entity == INVALID_ENTITY_ID) {
            LogError("尝试向无效实体添加组件");
            return nullptr;
        }
        
        auto componentArray = GetComponentArray<T>();
        if (!componentArray) {
            LogError("获取组件数组失败");
            return nullptr;
        }
        
        componentArray->InsertData(entity, component);
        COMPONENT_LogTrace("组件已添加到实体 " + std::to_string(entity) + ": " + std::string(typeid(T).name()));
        return component;
    }
    
    template<std::derived_from<Component> T>
    void RemoveComponent(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LogError("尝试从无效实体移除组件");
            return;
        }
        
        auto componentArray = GetComponentArray<T>();
        if (!componentArray) {
            LogError("获取组件数组失败");
            return;
        }
        
        componentArray->RemoveData(entity);
        COMPONENT_LogTrace("组件已从实体 " + std::to_string(entity) + " 移除: " + std::string(typeid(T).name()));
    }
    
    template<std::derived_from<Component> T>
    std::shared_ptr<T> GetComponent(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LogError("尝试从无效实体获取组件");
            return nullptr;
        }
        
        auto componentArray = GetComponentArray<T>();
        if (!componentArray) {
            LogError("获取组件数组失败");
            return nullptr;
        }
        
        auto component = componentArray->GetData(entity);
        if (!component) {
            COMPONENT_LogTrace("未找到实体 " + std::to_string(entity) + " 的组件: " + std::string(typeid(T).name()));
        }
        return component;
    }

    template<std::derived_from<Component> T>
    std::vector<std::shared_ptr<T>> GetAllComponents() {
        std::vector<std::shared_ptr<T>> components;
        auto componentArray = GetComponentArray<T>();
        
        if (!componentArray) {
            LogError("获取组件数组失败");
            return components;
        }
        
        for (auto const& pair : componentArray->entityToIndexMap) {
            EntityID entity = pair.first;
            components.push_back(componentArray->GetData(entity));
        }
        
        COMPONENT_LogTrace("已获取 " + std::to_string(components.size()) + " 个类型为: " + std::string(typeid(T).name()) + " 的组件");
        return components;
    }

    template<std::derived_from<Component> T>
    std::vector<std::shared_ptr<T>> GetAllDerivedComponents(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LogError("尝试从无效实体获取派生组件");
            return {};
        }
        
        // 遍历所有arrays，找到派生类组件
        std::vector<std::shared_ptr<T>> derivedComponents;
        for (auto const& componentArray : componentArrays) {
            if (componentArray && componentArray->HasData(entity)) {
                auto component = componentArray->GetAbstractData(entity);
                if (std::dynamic_pointer_cast<T>(component)) {
                    derivedComponents.push_back(std::static_pointer_cast<T>(component));
                }
            }
        }
        
        COMPONENT_LogTrace("已获取实体 " + std::to_string(entity) + " 的 " + std::to_string(derivedComponents.size()) + " 个派生组件: " + std::string(typeid(T).name()));
        return derivedComponents;
    }
    
    template<std::derived_from<Component> T>
    bool HasComponent(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LogError("尝试在无效实体上检查组件");
            return false;
        }
        
        auto componentArray = GetComponentArray<T>();
        if (!componentArray) {
            LogError("获取组件数组失败");
            return false;
        }
        
        bool hasComponent = componentArray->HasData(entity);
        
        COMPONENT_LogTrace("实体 " + std::to_string(entity) + " 的组件检查 (" + std::string(typeid(T).name()) + "): " + (hasComponent ? "true" : "false"));
        return hasComponent;
    }
    
    void EntityDestroyed(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LogError("尝试为无效实体销毁组件");
            return;
        }
        
        for (auto const& componentArray : componentArrays) {
            if (componentArray) {
                componentArray->EntityDestroyed(entity);
            }
        }
        
        COMPONENT_LogTrace("已清理销毁实体 " + std::to_string(entity) + " 的组件");
    }
    
    ComponentSignature GetSignature(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LogError("尝试为无效实体获取签名");
            return ComponentSignature();
        }
        
        ComponentSignature signature;

        for (auto const& componentArray : componentArrays) {
            if (componentArray && componentArray->HasData(entity)) {
                signature |= componentArray->GetTypeSignature();
            }
        }
        
        LogDebug("已获取实体 " + std::to_string(entity) + " 的签名");
        return signature;
    }
    
private:
    template<std::derived_from<Component> T>
    std::shared_ptr<ComponentArray<T>> GetComponentArray() {
        // 模板静态实例 + 首次登记（供 GetAllDerivedComponents/EntityDestroyed/GetSignature 遍历）
        static std::shared_ptr<ComponentArray<T>> array = std::make_shared<ComponentArray<T>>();
        static bool registered = (componentArrays.push_back(array), true);
        return array;
    }

    std::vector<std::shared_ptr<IComponentArray>> componentArrays;
};

}