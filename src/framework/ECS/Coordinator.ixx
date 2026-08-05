module;

#ifdef ENTITY_NUMBER_LOG
#define ENTITY_NUMBER_LogTrace(msg) LogTrace(msg)
#else
#define ENTITY_NUMBER_LogTrace(msg)
#endif

export module Framework.ECS:Coordinator;

import std;
import Logger;
import :Types;
import :Component;
import :Entity;
import :Event;
import :System;

namespace ECS
{
// 编译期系统类型列表（配合 Coordinator::RegisterSystems/InitializeSystems 折叠使用）
export template<typename... Ts>
struct SystemTypeList {};

// ==================== 协调器 ====================

export class Coordinator {
public:
    static Coordinator& GetInstance() {
        static Coordinator instance;
        return instance;
    }

    // 单例是否仍存活（static 析构顺序中 Coordinator 可能先于持有组件的对象析构；
    // 组件/系统析构函数在访问 ECS 前应先检查此标志，避免访问已销毁的 systemManager/eventManager）
    static bool IsAlive() { return g_ecsCoordinatorAlive; }

    ~Coordinator() { g_ecsCoordinatorAlive = false; }

    void Initialize() {
        componentManager = std::make_unique<ComponentManager>();
        systemManager = std::make_unique<SystemManager>();
        eventManager = std::make_unique<EventManager>();

        Entity::SetComponentManager(componentManager.get());
        Entity::SetEventManager(eventManager.get());
        System::SetEventManager(eventManager.get());

        // 完全重置实体状态（单例在测试间复用，必须清理）
        {
            std::scoped_lock<std::recursive_mutex> lock(entities_mutex);
            entities.clear();
        }
        entitySignatures.clear();
        pendingDestructions.clear();

        // 重置 ID 池：预填充一定范围的空闲 ID（分配 O(1) 取池；溢出区从 poolSize+1 递增）
        ResetEntityIDPool();

        // 清空残留事件（防止旧实体事件在 ID 复用时误伤新实体）
        eventManager->ClearAllEvents();
    }

    // 重置 ID 池：清空后预填充 1..poolSize 的空闲 ID
    void ResetEntityIDPool() {
        while (!freeEntities.empty()) freeEntities.pop();
        for (EntityID i = 1; i <= kEntityIDPoolSize; ++i) {
            freeEntities.push(i);
        }
        nextEntityID = kEntityIDPoolSize + 1; // 池耗尽后的溢出分配起点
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

    void DestroyAllEntities()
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
        pendingDestructions.clear();

        // 重置 ID 池：清空并重新预填充（否则第一局销毁的 ID 残留池中，
        // 与第二局重建的实体冲突，CreateEntity 直接覆盖会静默摧毁相机等现有实体）
        ResetEntityIDPool();

        // 清空积压事件：旧实体的事件与新实体的 ID 可能复用，
        // 残留事件处理时会误杀新场景实体（退出重进/重新开始的实体错乱根源）
        eventManager->ClearAllEvents();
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
        if (GetEntity(entity).lock()) {
            auto component = std::make_shared<T>(std::forward<Args>(args)...);
            componentManager->AddComponent<T>(entity, component);

            // 更新实体签名（身份并集：叶位 + 基类贡献位，与 ComponentManager::GetSignature 同语义）
            auto signature = entitySignatures[entity];
            signature |= GetComponentTypeSignature<T>();
            entitySignatures[entity] = signature;

            // 通知系统管理器（组件添加的必经通道：跳过它实体将不被任何系统匹配）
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

            // 更新实体签名（与 AddComponent 的身份并集严格互逆）
            auto signature = entitySignatures[entity];
            signature &= ~GetComponentTypeSignature<T>();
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

    // 获取系统（转发到 SystemManager）
    template<std::derived_from<System> T>
    std::shared_ptr<T> GetSystem() {
        return systemManager->GetSystem<T>();
    }

    // 编译时收集注册：RegisterSystems(SystemTypeList<A, B, ...>{})
    template<typename... Ts>
    void RegisterSystems(SystemTypeList<Ts...>) {
        (RegisterSystem<Ts>(), ...);
    }

    // 编译时收集初始化：InitializeSystems(SystemTypeList<A, B, ...>{})
    template<typename... Ts>
    void InitializeSystems(SystemTypeList<Ts...>) {
        ([this] {
            auto sys = systemManager->template GetSystem<Ts>();
            if (sys) {
                LogInfo(std::string("初始化系统: ") + typeid(Ts).name());
                sys->Initialize();
            } else {
                LogError("系统未注册: " + std::string(typeid(Ts).name()));
            }
        }(), ...);
    }

    // 用现有实体重估所有系统的匹配（应在系统 Initialize/RequireComponent 之后调用）
    void RefreshSystemMatches() {
        systemManager->RefreshEntities(entitySignatures);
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
        ENTITY_NUMBER_LogTrace("Update: 实体数量:" + std::to_string(entities.size()));

        // 先处理事件
        ProcessEvents();

        // 再更新系统
        systemManager->Update(deltaTime);

        // 帧末统一销毁本帧 DeferDestroy 的实体（系统迭代已结束，清理组件池/实体 map 安全）
        FlushPendingDestructions();
    }

    // 延迟销毁（帧内调用）：实体立即失活（从系统迭代/查询/事件订阅中消失），
    // 实际销毁（组件池/实体 map 清理）延后到本帧 Update 末尾统一执行。
    // 这样系统 Update 中任意位置请求销毁都安全：本帧后续代码不再见到该实体，
    // 且销毁不发生在任何遍历过程中。
    void DeferDestroy(EntityID entity) {
        if (entity == INVALID_ENTITY_ID) return;
        if (entities.find(entity) == entities.end()) return;        // 已不存在
        if (!pendingDestructions.insert(entity).second) return;     // 已排队（去重）

        // 立即失活：系统不再迭代、签名查询不再命中、实体级事件订阅失效
        systemManager->EntityDestroyed(entity);
        eventManager->UnsubscribeAll(entity);
        entitySignatures.erase(entity);
    }

    // 执行本帧排队的销毁（由 Coordinator::Update 帧末调用；实体已失活，仅剩内存清理）
    void FlushPendingDestructions() {
        if (pendingDestructions.empty()) return;
        for (auto entity : pendingDestructions) {
            DestroyEntity(entity);
        }
        pendingDestructions.clear();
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

private:
    Coordinator() = default;

    EntityID GetNextEntityID() {
        // ID 池策略：优先取池中空闲 ID（O(1)）；池中 ID 意外被占用（池残留防御）则丢弃，
        // 不会在池上做线性扫描
        while (!freeEntities.empty()) {
            EntityID id = freeEntities.front();
            freeEntities.pop();
            if (entities.find(id) == entities.end()) return id;
        }
        // 池空：递增分配（nextEntityID 与现存实体冲突仅发生在池/计数器重置异常时，防御跳过）
        EntityID id = nextEntityID++;
        while (entities.find(id) != entities.end()) id = nextEntityID++;
        return id;
    }

    std::unique_ptr<ComponentManager> componentManager;
    std::unique_ptr<SystemManager> systemManager;
    std::unique_ptr<EventManager> eventManager;
    std::unordered_map<EntityID, std::shared_ptr<Entity>> entities;
    std::unordered_map<EntityID, ComponentSignature> entitySignatures;
    std::queue<EntityID> freeEntities;
    EntityID nextEntityID = 1;

    // 预分配 ID 池大小（一局活跃实体峰值远小于此；池耗尽后从溢出区递增分配）
    static constexpr EntityID kEntityIDPoolSize = 4096;

    // 帧末销毁队列（DeferDestroy 入队，FlushPendingDestructions 帧末统一清理）
    std::unordered_set<EntityID> pendingDestructions;

    std::recursive_mutex entities_mutex;
};
}
