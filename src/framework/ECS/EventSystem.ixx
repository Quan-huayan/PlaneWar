module;

#include "../../pch.h"

export module Framework.ECS:EventSystem;

import <string>;
import <functional>;
import <memory>;
import <mutex>;

import Logger;
import :Event;
import :Types;

namespace ECS
{
// ==================== 事件系统 ====================

// 事件优先级枚举
export enum class EventPriority {
    LOW = 0,
    NORMAL = 1,
    HIGH = 2,
    CRITICAL = 3
};

// 事件系统类，作为事件系统的统一入口
export class EventSystem {
public:
    // 获取单例实例
    static EventSystem& GetInstance() {
        static EventSystem instance;
        return instance;
    }
    
    // 初始化事件系统
    void Initialize(std::shared_ptr<EventManager> eventManager) {
        std::scoped_lock<std::recursive_mutex> lock(mutex);
        if (!eventManager) {
            LOG_ERROR("尝试使用空的 EventManager 初始化 EventSystem");
            return;
        }
        this->eventManager = eventManager;
        initialized = true;
        LOG_INFO("EventSystem 初始化成功");
    }
    
    // 订阅事件（系统级别）
    template<typename EventType>
    void Subscribe(std::function<void(EntityID, std::shared_ptr<EventType>)> handler, EventPriority priority = EventPriority::NORMAL) {
        if (!IsInitialized()) {
            LOG_ERROR("EventSystem 未初始化，无法订阅事件");
            return;
        }
        
        eventManager->Subscribe<EventType>(std::move(handler));
        LOG_DEBUG("系统已订阅事件: " + std::string(typeid(EventType).name()));
    }
    
    // 订阅事件（实体级别）
    template<typename EventType>
    void Subscribe(EntityID entity, std::function<void(EntityID, std::shared_ptr<EventType>)> handler, EventPriority priority = EventPriority::NORMAL) {
        if (!IsInitialized()) {
            LOG_ERROR("EventSystem 未初始化，无法订阅事件");
            return;
        }
        
        eventManager->Subscribe(entity, std::move(handler));
        LOG_DEBUG("实体 " + std::to_string(entity) + " 已订阅事件: " + std::string(typeid(EventType).name()));
    }
    
    // 取消订阅（系统级别）
    template<typename EventType>
    void Unsubscribe() {
        if (!IsInitialized()) {
            LOG_ERROR("EventSystem 未初始化，无法取消订阅事件");
            return;
        }
        
        eventManager->Unsubscribe<EventType>();
        LOG_DEBUG("系统已取消订阅事件: " + std::string(typeid(EventType).name()));
    }
    
    // 取消订阅（实体级别）
    template<typename EventType>
    void Unsubscribe(EntityID entity) {
        if (!IsInitialized()) {
            LOG_ERROR("EventSystem 未初始化，无法取消订阅事件");
            return;
        }
        
        eventManager->Unsubscribe<EventType>(entity);
        LOG_DEBUG("实体 " + std::to_string(entity) + " 已取消订阅事件: " + std::string(typeid(EventType).name()));
    }
    
    // 触发事件（异步，放入队列）
    template<typename EventType, typename... Args>
    void Emit(EntityID sourceEntity, Args&&... args) {
        if (!IsInitialized()) {
            LOG_ERROR("EventSystem 未初始化，无法触发事件");
            return;
        }
        
        eventManager->Emit<EventType>(sourceEntity, std::forward<Args>(args)...);
    }
    
    // 触发事件（异步，放入队列，使用默认实体 ID）
    template<typename EventType, typename... Args>
    void Emit(Args&&... args) {
        Emit<EventType>(INVALID_ENTITY_ID, std::forward<Args>(args)...);
    }
    
    // 触发事件（立即处理）
    template<typename EventType, typename... Args>
    void EmitImmediate(EntityID sourceEntity, Args&&... args) {
        if (!IsInitialized()) {
            LOG_ERROR("EventSystem 未初始化，无法触发事件");
            return;
        }
        
        eventManager->EmitImmediate<EventType>(sourceEntity, std::forward<Args>(args)...);
    }
    
    // 触发事件（立即处理，使用默认实体 ID）
    template<typename EventType, typename... Args>
    void EmitImmediate(Args&&... args) {
        EmitImmediate<EventType>(INVALID_ENTITY_ID, std::forward<Args>(args)...);
    }
    
    // 处理队列中的所有事件
    void ProcessEvents() {
        if (!IsInitialized()) {
            LOG_ERROR("EventSystem 未初始化，无法处理事件");
            return;
        }
        
        eventManager->ProcessEvents();
    }
    
    // 清空所有事件
    void ClearAllEvents() {
        if (!IsInitialized()) {
            LOG_ERROR("EventSystem 未初始化，无法清空事件");
            return;
        }
        
        eventManager->ClearAllEvents();
    }
    
    // 获取待处理事件数量
    size_t GetPendingEventCount() const {
        if (!IsInitialized()) {
            LOG_ERROR("EventSystem 未初始化，无法获取待处理事件数量");
            return 0;
        }
        
        return eventManager->GetPendingEventCount();
    }
    
    // 检查事件系统是否已初始化
    bool IsInitialized() const {
        std::scoped_lock<std::recursive_mutex> lock(mutex);
        return initialized;
    }
    
    // 获取底层的 EventManager
    std::shared_ptr<EventManager> GetEventManager() {
        std::scoped_lock<std::recursive_mutex> lock(mutex);
        return eventManager;
    }
    
private:
    EventSystem() : initialized(false) {}
    
    bool initialized;
    std::shared_ptr<EventManager> eventManager;
    mutable std::recursive_mutex mutex;
};

} // namespace ECS