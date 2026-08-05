module;

export module Framework.ECS:System;

import std;
import Logger;

import :Types;
import :Entity;
import :Component;
import :Event;

namespace ECS
{
// ==================== 系统 ====================

export class System {
public:
    virtual ~System() {
        // 清理事件订阅（退出时 Coordinator 可能已析构，eventManager 指向已销毁成员，需先检查存活）
        if (g_ecsCoordinatorAlive && eventManager) {
            UnsubscribeAllEvents();
        }
        subscribedEvents.clear();
    }
    
    virtual void Initialize() {}
    virtual void Update(float deltaTime) = 0;
    virtual void Render() {}
    virtual void Shutdown() {}
    
    // ========== 事件相关方法 ==========
    
    // 订阅事件（系统级别）
    template<typename EventType>
    void Subscribe(std::function<void(EntityID, std::shared_ptr<EventType>)> handler) {
        if (eventManager) {
            eventManager->Subscribe<EventType>(std::move(handler));
            subscribedEvents.push_back(typeid(EventType));
        }
    }

    // 取消所有事件订阅
    void UnsubscribeAllEvents() {
        if (eventManager) {
            for (const auto& eventType : subscribedEvents) {
                eventManager->UnsubscribeSystemSubscriptionByTypeIndex(eventType);
            }
        }
        subscribedEvents.clear();
    }
    
    // ========== 实体管理方法 ==========
    
    void AddEntity(EntityID entity) {
        std::scoped_lock<std::recursive_mutex> lock(entitiesMutex);
        entities.insert(entity);
    }

    void RemoveEntity(EntityID entity) {
        std::scoped_lock<std::recursive_mutex> lock(entitiesMutex);
        entities.erase(entity);
    }

    std::unordered_set<EntityID> GetEntities() const {
        std::scoped_lock<std::recursive_mutex> lock(entitiesMutex);
        return entities;
    }
    
    const ComponentSignature& GetComponentSignature() const {
        return signature;
    }
    
    template<typename T>
    void RequireComponent() {
        if (!Entity::componentManager) {
            return;
        }
        
        ComponentTypeID componentType = Entity::componentManager->GetComponentType<T>();
        signature.set(componentType);
    }
    
    // 设置事件管理器
    static void SetEventManager(EventManager* manager) {
        eventManager = manager;
    }
    
protected:
    ComponentSignature signature;
    std::unordered_set<EntityID> entities;
    mutable std::recursive_mutex entitiesMutex;
    
    // 事件相关
    std::vector<std::type_index> subscribedEvents;
    static inline EventManager* eventManager = nullptr;
};

// 系统管理器
export class SystemManager {
public:
    template<std::derived_from<System> T>
    std::shared_ptr<T> RegisterSystem(int priority = 0) {
        const char* typeName = typeid(T).name();
        
        if (systemPriorities.find(typeName) != systemPriorities.end()) {
            return std::static_pointer_cast<T>(systems[typeName]);
        }
        
        auto system = std::make_shared<T>();
        systems.insert({typeName, system});
        systemPriorities.insert({typeName, priority});
        
        // 重新构建有序系统列表
        RebuildOrderedSystems();
        
        return system;
    }
    
    template<std::derived_from<System> T>
    void SetSignature(ComponentSignature signature) {
        const char* typeName = typeid(T).name();
        
        if (systems.find(typeName) == systems.end()) {
            return;
        }
        
        signatures.insert({typeName, signature});
    }
    
    void EntityDestroyed(EntityID entity) {
        for (auto const& system : orderedSystems) {
            system->RemoveEntity(entity);
        }
    }
    
    void EntitySignatureChanged(EntityID entity, ComponentSignature entitySignature) {
        for (auto const& pair : systems) {
            auto const& system = pair.second;
            // 使用系统自身的签名（RequireComponent 填充），而非从未填充的 signatures 表
            auto const& systemSignature = system->GetComponentSignature();

            // 检查实体是否匹配系统要求的所有组件
            if ((entitySignature & systemSignature) == systemSignature) {
                system->AddEntity(entity);
            } else {
                system->RemoveEntity(entity);
            }
        }
    }

    // 用现有实体的签名重估所有系统的匹配（系统注册/签名就绪后调用）
    void RefreshEntities(const std::unordered_map<EntityID, ComponentSignature>& entitySignatures) {
        for (auto const& [entity, signature] : entitySignatures) {
            EntitySignatureChanged(entity, signature);
        }
    }
    
    void Update(float deltaTime) {
        for (auto const& system : orderedSystems) {
            system->Update(deltaTime);
        }
    }

    template<std::derived_from<System> T>
    std::shared_ptr<T> GetSystem() {
        const char* typeName = typeid(T).name();
        
        if (systems.find(typeName) != systems.end()) {
            return std::static_pointer_cast<T>(systems[typeName]);
        }
        
        return nullptr;
    }
    
private:
    std::unordered_map<const char*, std::shared_ptr<System>> systems;
    std::unordered_map<const char*, ComponentSignature> signatures;
    std::unordered_map<const char*, int> systemPriorities;
    std::vector<std::shared_ptr<System>> orderedSystems;
    
    void RebuildOrderedSystems() {
        // 构建优先级和系统的映射
        std::vector<std::pair<int, std::shared_ptr<System>>> prioritySystemPairs;
        for (auto const& pair : systems) {
            int priority = systemPriorities[pair.first];
            prioritySystemPairs.emplace_back(priority, pair.second);
        }
        
        // 按优先级排序（优先级高的在前）
        std::sort(prioritySystemPairs.begin(), prioritySystemPairs.end(), 
                 [](const auto& a, const auto& b) {
                     return a.first > b.first;
                 });
        
        // 构建有序系统列表
        orderedSystems.clear();
        for (auto const& pair : prioritySystemPairs) {
            orderedSystems.push_back(pair.second);
        }
    }
};
}