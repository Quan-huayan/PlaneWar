module;

#include "pch.h"

#ifdef ENTITY_NUMBER_LOG
#define ENTITY_NUMBER_LOG_TRACE(msg) LOG_TRACE(msg)
#else
#define ENTITY_NUMBER_LOG_TRACE(msg)
#endif

export module Framework.ECS:Coordinator;

import <memory>;
import <typeindex>;
import <concepts>;
import <mutex>;
import <functional>;
import <queue>;

import :Types;
import :Component;
import :Entity;
import :Event;
import :EventSystem;
import :System;

namespace ECS
{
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
        
        // 初始化 EventSystem
        EventSystem::GetInstance().Initialize(eventManager.get());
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
            if(entity == INVALID_ENTITY_ID) continue;
            eventManager->UnsubscribeAll(entity);
            componentManager->EntityDestroyed(entity);
            systemManager->EntityDestroyed(entity);
        }
        {
            std::scoped_lock<std::recursive_mutex> lock(entities_mutex);
            entities.clear();
        }
        entitySignatures.clear();
        nextEntityID = 1; // 保持1，因为0是留给GameState的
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

    ComponentManager& GetComponentManager() {
        return *componentManager;
    }
    
    // 获取所有实体ID
    std::vector<EntityID> GetAllEntities() {
        std::vector<EntityID> result;
        for (const auto& pair : entities) {
            result.push_back(pair.first);
        }
        return result;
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
}