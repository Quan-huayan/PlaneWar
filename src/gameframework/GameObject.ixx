// GameObject.ixx
module;

export module GameFramework.GameObject;

import std;

import Utils;
import Framework;
import GameFramework.Components.SpriteComponent;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.NodeComponent;
import GameFramework.Components.ScriptComponent;

// 游戏对象（Entity的包装器，提供更方便的接口）
export class GameObject {
public:
    GameObject() = default;
    
    GameObject(ECS::EntityID id) : entityID(id) {
        entity_wptr = ECS::GetCoordinator().GetEntity(id);
    }
    
    static GameObject Create(const std::string& name = "GameObject") {
        auto& coordinator = ECS::GetCoordinator();
        auto entity_wptr = coordinator.CreateEntity();
        GameObject gameObject(entity_wptr.lock()->GetID());
        gameObject.SetName(name);
        gameObject.AddComponent<TransformComponent>();
        gameObject.AddComponent<NodeComponent>();
        return gameObject;
    }
    
    static GameObject CreateWithSprite(const std::string& name, const struct ColorF& color, float width, float height) {
        GameObject obj = Create(name);
        auto sprite = obj.AddComponent<SpriteComponent>();
        sprite->SetColor(color);
        sprite->SetSize(width, height);
        return obj;
    }
    
    ECS::EntityID GetID() const { return entityID; }
    
    template<typename T, typename... Args>
    std::shared_ptr<T> AddComponent(Args&&... args) {
        return ECS::GetCoordinator().AddComponent<T>(entityID, std::forward<Args>(args)...);
    }

    template<std::derived_from<ScriptComponent> T, typename... Args>
    std::shared_ptr<T> AddScriptComponent(Args&&... args) {
        auto component = ECS::GetCoordinator().AddComponent<T>(entityID, std::forward<Args>(args)...);
        component->entity = entity_wptr;
        component->StartOnce();    // 与 ScriptSystem 启动时统一经 StartOnce：防双 Start
        return component;
    }
    
    template<std::derived_from<ECS::Component> T>
    std::shared_ptr<T> GetComponent() {
        return ECS::GetCoordinator().GetComponent<T>(entityID);
    }
    
    template<std::derived_from<ECS::Component> T>
    bool HasComponent() {
        if (auto entity = entity_wptr.lock()) {
            return entity->HasComponent<T>();
        }
        return false;
    }
    
    template<typename T>
    void RemoveComponent() {
        ECS::GetCoordinator().RemoveComponent<T>(entityID);
    }
    
    std::string GetName() const {
        if (auto entity = entity_wptr.lock()) return entity->GetName();
        return "";
    }
    
    void SetName(const std::string& name) {
        if (auto entity = entity_wptr.lock()) entity->SetName(name);
    }
    
    std::string GetTag() const {
        if (auto entity = entity_wptr.lock()) return entity->GetTag();
        return "";
    }
    
    void SetTag(const std::string& tag) {
        if (auto entity = entity_wptr.lock()) entity->SetTag(tag);
    }
    
    bool IsActive() const {
        if (auto entity = entity_wptr.lock()) return entity->IsActive();
        return false;
    }
    
    void SetActive(bool active) {
        if (auto entity = entity_wptr.lock()) entity->SetActive(active);
    }
    
    void Destroy() {
        ECS::GetCoordinator().DestroyEntity(entityID);
        entityID = ECS::INVALID_ENTITY_ID;
        entity_wptr = std::shared_ptr<ECS::Entity>(nullptr);
    }
    
    TransformComponent* GetTransform() {
        return GetComponent<TransformComponent>().get();
    }
    
    void SetParent(GameObject parent) {
        if (auto node = GetComponent<NodeComponent>()) {
            node->SetParent(parent.GetID());
        }
    }
    
    GameObject GetParent() {
        if (auto node = GetComponent<NodeComponent>()) {
            return GameObject(node->GetParent());
        }
        return GameObject();
    }
    
    std::vector<GameObject> GetChildren() {
        std::vector<GameObject> children;
        
        if (auto node = GetComponent<NodeComponent>()) {
            for (auto childID : node->GetChildren()) {
                children.push_back(GameObject(childID));
            }
        }
        
        return children;
    }
    
    GameObject FindChild(const std::string& name) {
        auto children = GetChildren();
        for (auto& child : children) {
            if (child.GetName() == name) {
                return child;
            }
            
            auto found = child.FindChild(name);
            if (found.GetID() != ECS::INVALID_ENTITY_ID) {
                return found;
            }
        }
        
        return GameObject();
    }
    
    template<typename T>
    std::shared_ptr<T> GetComponentInChildren() {
        auto children = GetChildren();
        for (auto& child : children) {
            if (auto component = child.GetComponent<T>()) {
                return component;
            }
            
            if (auto found = child.GetComponentInChildren<T>()) {
                return found;
            }
        }
        
        return nullptr;
    }
    
    template<typename T>
    std::vector<std::shared_ptr<T>> GetComponentsInChildren() {
        std::vector<std::shared_ptr<T>> components;
        
        auto children = GetChildren();
        for (auto& child : children) {
            if (auto component = child.GetComponent<T>()) {
                components.push_back(component);
            }
            
            auto childComponents = child.GetComponentsInChildren<T>();
            components.insert(components.end(), childComponents.begin(), childComponents.end());
        }
        
        return components;
    }
    
    bool operator==(const GameObject& other) const {
        return entityID == other.entityID;
    }
    
    bool operator!=(const GameObject& other) const {
        return !(*this == other);
    }
    
    operator bool() const {
        return entityID != ECS::INVALID_ENTITY_ID && entity_wptr.lock() != nullptr;
    }
    
private:
    ECS::EntityID entityID = ECS::INVALID_ENTITY_ID;
    std::weak_ptr<ECS::Entity> entity_wptr = std::shared_ptr<ECS::Entity>(nullptr);
};