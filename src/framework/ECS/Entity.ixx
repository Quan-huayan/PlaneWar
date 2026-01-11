export module Framework.ECS:Entity;

import <concepts>;
import <functional>;
import <memory>;
import <string>;

import :Types;
import :Component;
import :Event;

namespace ECS
{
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
}