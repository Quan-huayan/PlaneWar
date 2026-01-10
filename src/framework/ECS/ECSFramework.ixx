// ECSFramework.ixx
module;

#include "../../pch.h"

#ifdef ENTITY_NUMBER_LOG
#define ENTITY_NUMBER_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define ENTITY_NUMBER_LOG_TRACE(msg)
#endif

#ifdef COMPONENT_LOG
#define COMPONENT_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define COMPONENT_LOG_TRACE(msg)
#endif

export module Framework:ECS;

import <array>;
import <unordered_map>;
import <set>;
import <bitset>;
import <unordered_set>;
import <queue>;
import <memory>;
import <typeindex>;
import <concepts>;
import <mutex>;
import <functional>;
import <atomic>;
import <vector>;
import <any>;
import <iostream>;

import Logger;
import :ErrorCodes;

// ECS核心框架
namespace ECS {

// 组件ID类型
export using ComponentTypeID = std::uint32_t;
// 实体ID类型
export using EntityID = std::uint32_t;
// 系统ID类型
export using SystemTypeID = std::uint32_t;
// 事件ID类型
export using EventTypeID = std::uint32_t;

// 常量定义
export constexpr EntityID INVALID_ENTITY_ID = 0xFFFFFFFF;
export constexpr EntityID INVALID_COMPONENT_TYPE_ID = 0xFFFFFFFF;
export constexpr EntityID INVALID_EVENT_TYPE_ID = 0xFFFFFFFF;
export constexpr ComponentTypeID MAX_COMPONENTS = 64;
export constexpr EntityID MAX_ENTITIES = 100000;
export constexpr EventTypeID MAX_EVENTS = 512;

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
    template<typename T> friend class ComponentArray;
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
export template<typename T>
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

// ==================== 事件系统 ====================

// 事件基类
export class Event {
public:
    virtual ~Event() = default;
    virtual std::string GetName() const { return "Event"; }
    EntityID GetSourceEntity() const { return sourceEntity; }
    void SetSourceEntity(EntityID entity) { sourceEntity = entity; }
    
private:
    EntityID sourceEntity = INVALID_ENTITY_ID;
};

// 事件包装器
export class EventWrapper {
public:
    EventWrapper() = default;
    
    template<std::derived_from<Event> T>
    EventWrapper(std::shared_ptr<T> event)
        : event(event), typeIndex(typeid(T)) {}
    
    template<std::derived_from<Event> T>
    std::shared_ptr<T> Get() const {
        return std::static_pointer_cast<T>(event);
    }
    
    bool IsValid() const { return event != nullptr; }
    std::type_index GetTypeIndex() const { return typeIndex; }
    
private:
    std::shared_ptr<Event> event;
    std::type_index typeIndex = typeid(void);
};

// 事件处理器接口
export class IEventHandler {
public:
    virtual ~IEventHandler() = default;
    virtual void HandleEvent(EntityID entity, const EventWrapper& event) = 0;
    virtual bool IsSystemHandler() const = 0;
};

// 实体事件处理器（用于实体间的事件传递）
export template<typename EventType>
class EntityEventHandler : public IEventHandler {
public:
    using HandlerFunc = std::function<void(EntityID, std::shared_ptr<EventType>)>;
    
    EntityEventHandler(HandlerFunc handler) 
        : handler(std::move(handler)) {}
    
    void HandleEvent(EntityID entity, const EventWrapper& event) override {
        if (auto typedEvent = event.Get<EventType>()) {
            handler(entity, typedEvent);
        }
    }
    
    bool IsSystemHandler() const override { return false; }
    
private:
    HandlerFunc handler;
};

// 系统事件处理器（用于系统处理事件）
export template<typename EventType>
class SystemEventHandler : public IEventHandler {
public:
    using HandlerFunc = std::function<void(EntityID, std::shared_ptr<EventType>)>;
    
    SystemEventHandler(HandlerFunc handler) 
        : handler(std::move(handler)) {}
    
    void HandleEvent(EntityID entity, const EventWrapper& event) override {
        if (auto typedEvent = event.Get<EventType>()) {
            handler(entity, typedEvent);
        }
    }
    
    bool IsSystemHandler() const override { return true; }
    
private:
    HandlerFunc handler;
};

export class ThreadSafeEventQueue {
public:
    // 入队事件（线程安全）
    void Push(EntityID entity, const EventWrapper& event) {
        std::scoped_lock<std::recursive_mutex> lock(queueMutex);
        eventQueue.push({entity, event});
    }
    
    // 批量出队事件（线程安全）
    std::vector<std::pair<EntityID, EventWrapper>> PopAll() {
        std::scoped_lock<std::recursive_mutex> lock(queueMutex);
        std::vector<std::pair<EntityID, EventWrapper>> events;
        
        while (!eventQueue.empty()) {
            events.push_back(eventQueue.front());
            eventQueue.pop();
        }
        
        return events;
    }
    
    // 获取队列大小
    size_t Size() const {
        std::scoped_lock<std::recursive_mutex> lock(queueMutex);
        return eventQueue.size();
    }
    
    // 清空队列
    void Clear() {
        std::scoped_lock<std::recursive_mutex> lock(queueMutex);
        std::queue<std::pair<EntityID, EventWrapper>> empty;
        std::swap(eventQueue, empty);
    }
    
private:
    std::queue<std::pair<EntityID, EventWrapper>> eventQueue;
    mutable std::recursive_mutex queueMutex;
};

export class EventManager {
public:
    // 订阅事件（实体级别）
    template<typename EventType>
    void Subscribe(EntityID entity, 
                   std::function<void(EntityID, std::shared_ptr<EventType>)> handler) {
        if (entity == INVALID_ENTITY_ID) {
            LOG_ERROR("尝试使用无效实体订阅事件");
            return;
        }
        
        if (!handler) {
            LOG_ERROR("尝试使用空事件处理器订阅");
            return;
        }
        
        std::scoped_lock<std::recursive_mutex> lock(subscriptionMutex);
        auto eventHandler = std::make_shared<EntityEventHandler<EventType>>(std::move(handler));
        // 注册事件类型
        EventTypeID eventType = RegisterEventType<EventType>();
        
        // 存储事件处理器
        entitySubscriptions[entity][eventType].push_back(eventHandler);
        LOG_DEBUG("实体 " + std::to_string(entity) + " 已订阅事件: " + std::string(typeid(EventType).name()));
    }
    
    // 订阅事件（系统级别）
    template<typename EventType>
    void Subscribe(std::function<void(EntityID, std::shared_ptr<EventType>)> handler) {
        if (!handler) {
            LOG_ERROR("尝试使用空事件处理器订阅");
            return;
        }
        
        std::scoped_lock<std::recursive_mutex> lock(subscriptionMutex);
        auto eventHandler = std::make_shared<SystemEventHandler<EventType>>(std::move(handler));
        // 注册事件类型
        EventTypeID eventType = RegisterEventType<EventType>();
        
        // 存储系统级别处理器
        systemSubscriptions[eventType].push_back(eventHandler);
        LOG_DEBUG("系统已订阅事件: " + std::string(typeid(EventType).name()));
    }
    
    // 取消订阅（实体级别）
    template<typename EventType>
    void Unsubscribe(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LOG_ERROR("尝试使用无效实体取消订阅事件");
            return;
        }
        
        std::scoped_lock<std::recursive_mutex> lock(subscriptionMutex);
        EventTypeID eventType = GetEventTypeID<EventType>();
        
        auto entityIt = entitySubscriptions.find(entity);
        if (entityIt != entitySubscriptions.end()) {
            entityIt->second.erase(eventType);
            
            // 如果实体没有其他订阅，移除实体条目
            if (entityIt->second.empty()) {
                entitySubscriptions.erase(entityIt);
            }
            LOG_DEBUG("实体 " + std::to_string(entity) + " 已取消订阅事件: " + std::string(typeid(EventType).name()));
        }
    }
    
    // 取消订阅（系统级别）
    template<typename EventType>
    void Unsubscribe() {
        std::scoped_lock<std::recursive_mutex> lock(subscriptionMutex);
        EventTypeID eventType = GetEventTypeID<EventType>();
        
        auto systemIt = systemSubscriptions.find(eventType);
        if (systemIt != systemSubscriptions.end()) {
            systemSubscriptions.erase(systemIt);
            LOG_DEBUG("系统已取消订阅事件: " + std::string(typeid(EventType).name()));
        }
    }
    
    // 取消所有系统级别订阅
    void UnsubscribeAllSystemSubscriptions() {
        std::scoped_lock<std::recursive_mutex> lock(subscriptionMutex);
        size_t count = systemSubscriptions.size();
        systemSubscriptions.clear();
        LOG_DEBUG("已取消所有系统订阅: " + std::to_string(count) + " 个订阅已移除");
    }
    
    // 取消特定类型索引的系统级别订阅
    void UnsubscribeSystemSubscriptionByTypeIndex(std::type_index typeIndex) {
        std::scoped_lock<std::recursive_mutex> lock(subscriptionMutex);
        auto typeIt = eventTypeMap.find(typeIndex);
        if (typeIt != eventTypeMap.end()) {
            EventTypeID eventTypeID = typeIt->second;
            systemSubscriptions.erase(eventTypeID);
            LOG_DEBUG("系统已按类型索引取消订阅事件");
        }
    }
    
    // 取消所有订阅（实体级别）
    void UnsubscribeAll(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) {
            LOG_ERROR("尝试为无效实体取消所有事件订阅");
            return;
        }
        
        std::scoped_lock<std::recursive_mutex> lock(subscriptionMutex);
        auto entityIt = entitySubscriptions.find(entity);
        if (entityIt != entitySubscriptions.end()) {
            size_t count = entityIt->second.size();
            entitySubscriptions.erase(entityIt);
            LOG_DEBUG("已取消实体 " + std::to_string(entity) + " 的所有事件订阅: " + std::to_string(count) + " 个订阅已移除");
        }
    }
    
    // 触发事件（立即处理）
    template<typename EventType, typename... Args>
    void EmitImmediate(EntityID sourceEntity, Args&&... args) {
        auto event = std::make_shared<EventType>(std::forward<Args>(args)...);
        if (!event) {
            LOG_ERROR("创建事件失败");
            return;
        }
        
        event->SetSourceEntity(sourceEntity);
        EventWrapper eventWrapper(event);
        
        EventTypeID eventType = GetEventTypeID<EventType>();
        
        std::scoped_lock<std::recursive_mutex> lock(subscriptionMutex);
        
        // 处理系统级别订阅
        auto systemIt = systemSubscriptions.find(eventType);
        if (systemIt != systemSubscriptions.end()) {
            for (auto& handler : systemIt->second) {
                handler->HandleEvent(sourceEntity, eventWrapper);
            }
        }
        
        // 处理实体级别订阅
        auto entityIt = entitySubscriptions.find(sourceEntity);
        if (entityIt != entitySubscriptions.end()) {
            auto eventIt = entityIt->second.find(eventType);
            if (eventIt != entityIt->second.end()) {
                for (auto& handler : eventIt->second) {
                    handler->HandleEvent(sourceEntity, eventWrapper);
                }
            }
        }
        
        LOG_DEBUG("已触发立即事件: " + std::string(typeid(EventType).name()) + " 来自实体 " + std::to_string(sourceEntity));
    }
    
    // 触发事件（异步，放入队列）
    template<typename EventType, typename... Args>
    void Emit(EntityID sourceEntity, Args&&... args) {
        auto event = std::make_shared<EventType>(std::forward<Args>(args)...);
        if (!event) {
            LOG_ERROR("创建事件失败");
            return;
        }
        
        event->SetSourceEntity(sourceEntity);
        EventWrapper eventWrapper(event);
        
        eventQueue.Push(sourceEntity, eventWrapper);
        LOG_DEBUG("已将事件加入队列: " + std::string(typeid(EventType).name()) + " 来自实体 " + std::to_string(sourceEntity));
    }
    
    // 处理队列中的所有事件
    void ProcessEvents() {
        auto events = eventQueue.PopAll();
        size_t eventCount = events.size();
        
        if (eventCount > 0) {
            LOG_DEBUG("正在处理 " + std::to_string(eventCount) + " 个队列事件");
        }
        
        for (const auto& [entity, eventWrapper] : events) {
            std::scoped_lock<std::recursive_mutex> lock(subscriptionMutex);
            
            // 获取事件类型
            auto typeIt = eventTypeMap.find(eventWrapper.GetTypeIndex());
            if (typeIt == eventTypeMap.end()) continue;
            
            EventTypeID eventType = typeIt->second;
            
            // 处理系统级别订阅
            auto systemIt = systemSubscriptions.find(eventType);
            if (systemIt != systemSubscriptions.end()) {
                for (auto& handler : systemIt->second) {
                    handler->HandleEvent(entity, eventWrapper);
                }
            }
            
            // 处理实体级别订阅
            auto entityIt = entitySubscriptions.find(entity);
            if (entityIt != entitySubscriptions.end()) {
                auto eventIt = entityIt->second.find(eventType);
                if (eventIt != entityIt->second.end()) {
                    for (auto& handler : eventIt->second) {
                        handler->HandleEvent(entity, eventWrapper);
                    }
                }
            }
        }
    }
    
    // 获取事件类型ID
    template<typename EventType>
    EventTypeID GetEventTypeID() {
        std::type_index typeIndex = typeid(EventType);
        std::scoped_lock<std::recursive_mutex> lock(subscriptionMutex);
        
        auto it = eventTypeMap.find(typeIndex);
        if (it != eventTypeMap.end()) {
            return it->second;
        }
        
        // 注册新的事件类型
        EventTypeID newTypeID = nextEventTypeID++;
        eventTypeMap[typeIndex] = newTypeID;
        LOG_DEBUG("已注册新事件类型: " + std::string(typeid(EventType).name()) + "  ID: " + std::to_string(newTypeID));
        return newTypeID;
    }
    
    // 清空所有事件
    void ClearAllEvents() {
        eventQueue.Clear();
        LOG_DEBUG("已清除所有队列事件");
    }
    
    // 获取待处理事件数量
    size_t GetPendingEventCount() const {
        size_t count = eventQueue.Size();
        LOG_DEBUG("待处理事件数量: " + std::to_string(count));
        return count;
    }
    
private:
    template<typename EventType>
    EventTypeID RegisterEventType() {
        try {
            std::type_index typeIndex = typeid(EventType);
            if (eventTypeMap.find(typeIndex) == eventTypeMap.end()) {
                EventTypeID newTypeID = nextEventTypeID++;
                eventTypeMap[typeIndex] = newTypeID;
                LOG_DEBUG("已注册新事件类型: " + std::string(typeid(EventType).name()) + "  ID: " + std::to_string(newTypeID));
                return newTypeID;
            }
            return eventTypeMap[typeIndex];
        }
        catch (const std::exception& e) {
            LOG_ERROR(std::string("注册事件类型失败: ") + e.what());
            return INVALID_EVENT_TYPE_ID;
        }
    }
    
private:
    // 事件类型映射
    std::unordered_map<std::type_index, EventTypeID> eventTypeMap;
    
    // 订阅关系：实体ID -> 事件类型 -> 处理器列表
    std::unordered_map<EntityID, 
        std::unordered_map<EventTypeID, 
            std::vector<std::shared_ptr<IEventHandler>>>> entitySubscriptions;
    
    // 系统级别订阅：事件类型 -> 处理器列表
    std::unordered_map<EventTypeID, 
        std::vector<std::shared_ptr<IEventHandler>>> systemSubscriptions;
    
    // 事件队列
    ThreadSafeEventQueue eventQueue;
    
    // 线程安全
    mutable std::recursive_mutex subscriptionMutex;
    
    // 事件类型计数器
    static EventTypeID nextEventTypeID;
};

EventTypeID EventManager::nextEventTypeID = 0;

// ==================== 实体类 ====================

export class Entity {
public:
    Entity() : id(INVALID_ENTITY_ID) {}
    Entity(EntityID id) : id(id) {}
    
    EntityID GetID() const { return id; }
    
    // ========== 事件相关方法 ==========
    
    // 订阅事件
    template<typename EventType>
    void Subscribe(std::function<void(EntityID, std::shared_ptr<EventType>)> handler) {
        if (eventManager) {
            eventManager->Subscribe<EventType>(id, std::move(handler));
        }
    }
    
    // 触发事件（立即处理）
    template<typename EventType, typename... Args>
    void EmitImmediate(Args&&... args) {
        if (eventManager) {
            eventManager->EmitImmediate<EventType>(id, std::forward<Args>(args)...);
        }
    }
    
    // 触发事件（异步）
    template<typename EventType, typename... Args>
    void Emit(Args&&... args) {
        if (eventManager) {
            eventManager->Emit<EventType>(id, std::forward<Args>(args)...);
        }
    }
    
    // 取消订阅事件
    template<typename EventType>
    void Unsubscribe() {
        if (eventManager) {
            eventManager->Unsubscribe<EventType>(id);
        }
    }
    
    // 取消订阅所有事件
    void UnsubscribeAll() {
        if (eventManager) {
            eventManager->UnsubscribeAll(id);
        }
    }
    
    // ========== 组件相关方法 ==========
    
    template<std::derived_from<Component> T, typename... Args>
    std::shared_ptr<T> AddComponent(Args&&... args) {
        // 确保ComponentManager已设置
        if (!componentManager) {
            return nullptr;
        }
        
        auto component = std::make_shared<T>(std::forward<Args>(args)...);
        return componentManager->AddComponent<T>(id, component);
    }
    
    template<std::derived_from<Component> T>
    std::shared_ptr<T> GetComponent() {
        if (!componentManager) {
            return nullptr;
        }
        
        return componentManager->GetComponent<T>(id);
    }

    template<std::derived_from<Component> T>
    std::vector<std::shared_ptr<T>> GetAllComponents() {
        if (!componentManager) {
            return {};
        }
        
        return componentManager->GetAllComponents<T>();
    }

    template<std::derived_from<Component> T>
    std::vector<std::shared_ptr<T>> GetAllDerivedComponents() {
        if (!componentManager) {
            return {};
        }
        
        return componentManager->GetAllDerivedComponents<T>(id);
    }
    
    template<std::derived_from<Component> T>
    bool HasComponent() {
        if (!componentManager) {
            return false;
        }
        
        return componentManager->HasComponent<T>(id);
    }
    
    template<std::derived_from<Component> T>
    void RemoveComponent() {
        if (componentManager) {
            componentManager->RemoveComponent<T>(id);
        }
    }
    
    bool IsActive() const { return active; }
    void SetActive(bool active) { this->active = active; }
    
    std::string GetName() const { return name; }
    void SetName(const std::string& name) { this->name = name; }
    
    std::string GetTag() const { return tag; }
    void SetTag(const std::string& tag) { this->tag = tag; }
    
    // 设置管理器
    static void SetComponentManager(ComponentManager* manager) {
        componentManager = manager;
    }
    
    static void SetEventManager(EventManager* manager) {
        eventManager = manager;
    }
    
private:
    EntityID id;
    bool active = true;
    std::string name = "Entity";
    std::string tag = "Default";
    
    static inline ComponentManager* componentManager = nullptr;
    static inline EventManager* eventManager = nullptr;

    friend class System;
};

// ==================== 系统 ====================

export class System {
public:
    virtual ~System() {
        // 清理事件订阅
        UnsubscribeAllEvents();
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
            auto const& type = pair.first;
            auto const& system = pair.second;
            auto const& systemSignature = signatures[type];
            
            // 检查实体是否匹配系统要求的所有组件
            if ((entitySignature & systemSignature) == systemSignature) {
                system->AddEntity(entity);
            } else {
                system->RemoveEntity(entity);
            }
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

// ==================== 协调器 ====================

export class Coordinator {
public:
    static Coordinator& GetInstance() {
        static Coordinator instance;
        return instance;
    }
    
    void Initialize() {
        componentManager = std::make_unique<ComponentManager>();
        systemManager = std::make_unique<SystemManager>();
        eventManager = std::make_unique<EventManager>();
        
        Entity::SetComponentManager(componentManager.get());
        Entity::SetEventManager(eventManager.get());
        System::SetEventManager(eventManager.get());
    }
    
    // 实体管理
    std::weak_ptr<Entity> CreateEntity() {
        EntityID entityID = GetNextEntityID();
        std::shared_ptr<Entity> entity = std::make_shared<Entity>(entityID);
        entities[entityID] = entity;
        entitySignatures[entityID] = ComponentSignature();
        
        return entity;
    }
    
    void DestroyEntity(EntityID entity) {
        if (entities.find(entity) == entities.end()) {
            return;
        }
        
        eventManager->UnsubscribeAll(entity);
        componentManager->EntityDestroyed(entity);
        systemManager->EntityDestroyed(entity);
        
        {
            std::scoped_lock<std::recursive_mutex> lock(entities_mutex);
            entities.erase(entity);
        }
        entitySignatures.erase(entity);
        freeEntities.push(entity);
    }

    void DestoryAllEntities()
    {
        for(auto entityPair: entities)
        {
            auto entity = entityPair.first;
            eventManager->UnsubscribeAll(entity);
            componentManager->EntityDestroyed(entity);
            systemManager->EntityDestroyed(entity);
        }
        {
            std::scoped_lock<std::recursive_mutex> lock(entities_mutex);
            entities.clear();
        }
        entitySignatures.clear();
        nextEntityID = 0;
    }
    
    std::weak_ptr<Entity> GetEntity(EntityID entity) {
        auto it = entities.find(entity);
        if (it != entities.end()) {
            return it->second;
        }
        return std::shared_ptr<Entity>(nullptr);
    }
    
    // 组件管理
    template<typename T>
    void RegisterComponent() {
        componentManager->RegisterComponent<T>();
    }
    
    template<typename T, typename... Args>
    std::shared_ptr<T> AddComponent(EntityID entity, Args&&... args) {
        if (auto entityPtr = GetEntity(entity).lock()) {
            auto component = entityPtr->AddComponent<T>(std::forward<Args>(args)...);
            
            // 更新实体签名
            auto signature = entitySignatures[entity];
            signature.set(componentManager->GetComponentType<T>());
            entitySignatures[entity] = signature;
            
            // 通知系统管理器
            systemManager->EntitySignatureChanged(entity, signature);
            
            return component;
        }
        return nullptr;
    }
    
    template<std::derived_from<Component> T>
    std::shared_ptr<T> GetComponent(EntityID entity) {
        if (auto entityPtr = GetEntity(entity).lock()) {
            return entityPtr->GetComponent<T>();
        }
        return nullptr;
    }

    template<std::derived_from<Component> T>
    std::vector<std::shared_ptr<T>> GetAllComponents(EntityID entity) {
        if (auto entityPtr = GetEntity(entity).lock()) {
            return entityPtr->GetAllComponents<T>();
        }
        return {};
    }

    template<std::derived_from<Component> T>
    std::vector<std::shared_ptr<T>> GetAllDerivedComponents(EntityID entity) {
        if (auto entityPtr = GetEntity(entity).lock()) {
            return entityPtr->GetAllDerivedComponents<T>();
        }
        return {};
    }
    
    template<std::derived_from<Component> T>
    void RemoveComponent(EntityID entity) {
        if (auto entityPtr = GetEntity(entity).lock()) {
            entityPtr->RemoveComponent<T>();
            
            // 更新实体签名
            auto signature = entitySignatures[entity];
            signature.reset(componentManager->GetComponentType<T>());
            entitySignatures[entity] = signature;
            
            // 通知系统管理器
            systemManager->EntitySignatureChanged(entity, signature);
        }
    }
    
    // 系统管理
    template<std::derived_from<System> T>
    std::shared_ptr<T> RegisterSystem() {
        return systemManager->RegisterSystem<T>();
    }
    
    template<std::derived_from<System> T>
    void SetSystemSignature(ComponentSignature signature) {
        systemManager->SetSignature<T>(signature);
    }
    
    // 事件管理
    template<typename EventType>
    void SubscribeEvent(std::function<void(EntityID, std::shared_ptr<EventType>)> handler) {
        eventManager->Subscribe<EventType>(std::move(handler));
    }
    
    template<typename EventType, typename... Args>
    void EmitEvent(EntityID sourceEntity, Args&&... args) {
        eventManager->Emit<EventType>(sourceEntity, std::forward<Args>(args)...);
    }
    
    template<typename EventType, typename... Args>
    void EmitEventImmediate(EntityID sourceEntity, Args&&... args) {
        eventManager->EmitImmediate<EventType>(sourceEntity, std::forward<Args>(args)...);
    }
    
    void ProcessEvents() {
        eventManager->ProcessEvents();
    }
    
    size_t GetPendingEventCount() const {
        return eventManager->GetPendingEventCount();
    }
    
    void ClearAllEvents() {
        eventManager->ClearAllEvents();
    }
    
    // 查询
    std::vector<EntityID> GetEntitiesWithSignature(ComponentSignature signature) {
        std::vector<EntityID> result;
        
        for (auto const& pair : entitySignatures) {
            EntityID entity = pair.first;
            ComponentSignature entitySignature = pair.second;
            
            if ((entitySignature & signature) == signature) {
                result.push_back(entity);
            }
        }
        
        return result;
    }
    
    template<std::derived_from<Component>... Components>
    std::vector<EntityID> GetEntitiesWithComponents() {
        ComponentSignature signature;
        ((signature.set(componentManager->GetComponentType<Components>())), ...);
        return GetEntitiesWithSignature(signature);
    }
    
    void Update(float deltaTime) {
        ENTITY_NUMBER_LOG_TRACE("Update: 实体数量:" + std::to_string(entities.size()));
        
        // 先处理事件
        ProcessEvents();
        
        // 再更新系统
        systemManager->Update(deltaTime);
    }

    SystemManager& GetSystemManager() {
        return *systemManager;
    }
    
    EventManager& GetEventManager() {
        return *eventManager;
    }

    // entityID 0 留给 GameState. 只能调用一次.
    std::unique_ptr<Entity> GetGameEntity() {
        auto entityGame = entities.find(GAME_ENTITY_ID);
        if (entityGame == entities.end()) { // 说明id为0的不存在
            auto gameEntityPtr = std::make_unique<Entity>();
            entities[0] = std::shared_ptr<Entity>(gameEntityPtr.get()); // 强行创建共享指针：安全性由ID0不能访问保证
            return std::move(gameEntityPtr); // 移走引用
        }
        return nullptr;
    }
    
private:
    Coordinator() = default;
    
    EntityID GetNextEntityID() {
        if (!freeEntities.empty()) {
            EntityID id = freeEntities.front();
            freeEntities.pop();
            return id;
        }
        
        return nextEntityID++;
    }
    
    std::unique_ptr<ComponentManager> componentManager;
    std::unique_ptr<SystemManager> systemManager;
    std::unique_ptr<EventManager> eventManager;
    std::unordered_map<EntityID, std::shared_ptr<Entity>> entities;
    std::unordered_map<EntityID, ComponentSignature> entitySignatures;
    std::queue<EntityID> freeEntities;
    EntityID nextEntityID = 1;

    std::recursive_mutex entities_mutex;

    const EntityID GAME_ENTITY_ID = 0;
};

// 全局访问器
export inline Coordinator& GetCoordinator() {
    return Coordinator::GetInstance();
}

} // namespace ECS