// ECSFramework.ixx
module;

#include "../../pch.h"

#ifdef COMPONENT_LOG
#define COMPONENT_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define COMPONENT_LOG_TRACE(msg)
#endif

export module Framework.ECS:Component;

import <string>;
import <concepts>;
import <memory>;
import <typeindex>;
import <array>;
import <unordered_map>;
import <mutex>;
import <bitset>;

import Logger;
import :Types;

namespace ECS
{

// ==================== 组件系统 ====================

// 组件基类
export class Component {
public:
    virtual ~Component() = default;
    virtual std::string GetName() const { return "Component"; }
    virtual void Serialize(std::stringstream& ss) const {}
    virtual void Deserialize(std::stringstream& ss) {}
    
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

// 组件签名（用于实体查询）
export using ComponentSignature = std::bitset<MAX_COMPONENTS>;

// 组件数组接口
export class IComponentArray {
public:
    virtual ~IComponentArray() = default;
    virtual void EntityDestroyed(EntityID entity) = 0;
    virtual bool HasData(EntityID entity) = 0;
    virtual std::shared_ptr<Component> GetAbstractData(EntityID entity) = 0;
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
        const char* typeName = typeid(T).name();
        
        if (componentTypes.find(typeName) != componentTypes.end()) {
            LOG_WARNING("组件已注册: " + std::string(typeName));
            return componentTypes[typeName];
        }
        
        ComponentTypeID newID = nextComponentTypeID++;
        componentTypes.insert({typeName, newID});
        componentArrays.insert({typeName, std::make_shared<ComponentArray<T>>()});
        
        LOG_TRACE("组件已注册: " + std::string(typeName));
        return newID;
    }
    
    template<std::derived_from<Component> T>
    ComponentTypeID GetComponentType() {
        const char* typeName = typeid(T).name();
        
        if (componentTypes.find(typeName) == componentTypes.end()) {
            LOG_INFO("未找到组件类型，正在注册: " + std::string(typeName));
            return RegisterComponent<T>();
        }
        
        return componentTypes[typeName];
    }
    
    template<std::derived_from<Component> T>
    std::shared_ptr<T> AddComponent(EntityID entity, std::shared_ptr<T> component) {
        if (!component) {
            LOG_ERROR("尝试添加空组件");
            return nullptr;
        }
        
        if (entity == INVALID_ENTITY_ID) {
            LOG_ERROR("尝试向无效实体添加组件");
            return nullptr;
        }
        
        auto componentArray = GetComponentArray<T>();
        if (!componentArray) {
            LOG_ERROR("获取组件数组失败");
            return nullptr;
        }
        
        componentArray->InsertData(entity, component);
        COMPONENT_LOG_TRACE("组件已添加到实体 " + std::to_string(entity) + ": " + std::string(typeid(T).name()));
        return component;
    }
    
    template<std::derived_from<Component> T>
    void RemoveComponent(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LOG_ERROR("尝试从无效实体移除组件");
            return;
        }
        
        auto componentArray = GetComponentArray<T>();
        if (!componentArray) {
            LOG_ERROR("获取组件数组失败");
            return;
        }
        
        componentArray->RemoveData(entity);
        COMPONENT_LOG_TRACE("组件已从实体 " + std::to_string(entity) + " 移除: " + std::string(typeid(T).name()));
    }
    
    template<std::derived_from<Component> T>
    std::shared_ptr<T> GetComponent(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LOG_ERROR("尝试从无效实体获取组件");
            return nullptr;
        }
        
        auto componentArray = GetComponentArray<T>();
        if (!componentArray) {
            LOG_ERROR("获取组件数组失败");
            return nullptr;
        }
        
        auto component = componentArray->GetData(entity);
        if (!component) {
            COMPONENT_LOG_TRACE("未找到实体 " + std::to_string(entity) + " 的组件: " + std::string(typeid(T).name()));
        }
        return component;
    }

    template<std::derived_from<Component> T>
    std::vector<std::shared_ptr<T>> GetAllComponents() {
        std::vector<std::shared_ptr<T>> components;
        auto componentArray = GetComponentArray<T>();
        
        if (!componentArray) {
            LOG_ERROR("获取组件数组失败");
            return components;
        }
        
        for (auto const& pair : componentArray->entityToIndexMap) {
            EntityID entity = pair.first;
            components.push_back(componentArray->GetData(entity));
        }
        
        COMPONENT_LOG_TRACE("已获取 " + std::to_string(components.size()) + " 个类型为: " + std::string(typeid(T).name()) + " 的组件");
        return components;
    }

    template<std::derived_from<Component> T>
    std::vector<std::shared_ptr<T>> GetAllDerivedComponents(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LOG_ERROR("尝试从无效实体获取派生组件");
            return {};
        }
        
        // 遍历所有arrays，找到派生类组件
        std::vector<std::shared_ptr<T>> derivedComponents;
        for (auto const& pair : componentArrays) {
            auto const& componentArray = pair.second;
            if (componentArray && componentArray->HasData(entity)) {
                auto component = componentArray->GetAbstractData(entity);
                if (std::dynamic_pointer_cast<T>(component)) {
                    derivedComponents.push_back(std::static_pointer_cast<T>(component));
                }
            }
        }
        
        COMPONENT_LOG_TRACE("已获取实体 " + std::to_string(entity) + " 的 " + std::to_string(derivedComponents.size()) + " 个派生组件: " + std::string(typeid(T).name()));
        return derivedComponents;
    }
    
    template<std::derived_from<Component> T>
    bool HasComponent(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LOG_ERROR("尝试在无效实体上检查组件");
            return false;
        }
        
        auto componentArray = GetComponentArray<T>();
        if (!componentArray) {
            LOG_ERROR("获取组件数组失败");
            return false;
        }
        
        bool hasComponent = componentArray->HasData(entity);
        
        COMPONENT_LOG_TRACE("实体 " + std::to_string(entity) + " 的组件检查 (" + std::string(typeid(T).name()) + "): " + (hasComponent ? "true" : "false"));
        return hasComponent;
    }
    
    void EntityDestroyed(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LOG_ERROR("尝试为无效实体销毁组件");
            return;
        }
        
        for (auto const& pair : componentArrays) {
            auto const& component = pair.second;
            if (component) {
                component->EntityDestroyed(entity);
            }
        }
        
        COMPONENT_LOG_TRACE("已清理销毁实体 " + std::to_string(entity) + " 的组件");
    }
    
    ComponentSignature GetSignature(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LOG_ERROR("尝试为无效实体获取签名");
            return ComponentSignature();
        }
        
        ComponentSignature signature;
        
        for (auto const& pair : componentArrays) {
            if (pair.second && pair.second->HasData(entity)) {
                auto typeIt = componentTypes.find(pair.first);
                if (typeIt != componentTypes.end()) {
                    ComponentTypeID componentType = typeIt->second;
                    signature.set(componentType);
                }
            }
        }
        
        LOG_DEBUG("已获取实体 " + std::to_string(entity) + " 的签名");
        return signature;
    }
    
private:
    std::unordered_map<const char*, ComponentTypeID> componentTypes;
    std::unordered_map<const char*, std::shared_ptr<class IComponentArray>> componentArrays;
    ComponentTypeID nextComponentTypeID = 0;

    template<std::derived_from<Component> T>
    std::shared_ptr<ComponentArray<T>> GetComponentArray() {
        const char* typeName = typeid(T).name();

        if (componentTypes.find(typeName) == componentTypes.end()) {
            LOG_DEBUG("未找到组件数组，正在注册组件: " + std::string(typeName));
            RegisterComponent<T>();
        }

        auto componentArray = std::static_pointer_cast<ComponentArray<T>>(componentArrays[typeName]);
        if (!componentArray) {
            LOG_ERROR("获取组件数组失败: " + std::string(typeName));
            return nullptr;
        }
        return componentArray;
    }
};

}