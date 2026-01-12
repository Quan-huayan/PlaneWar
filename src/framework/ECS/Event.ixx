module;

#include "pch.h"

export module Framework.ECS:Event;

import <string>;
import <concepts>;
import <memory>;
import <typeindex>;
import <functional>;
import <mutex>;
import <vector>;
import <queue>;
import <unordered_map>;
import Logger;
import :Types;

namespace ECS
{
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

    //
    std::shared_ptr<Event> GetRaw() const { return event;}
    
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
}