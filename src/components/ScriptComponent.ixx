export module StarSurvivor.Components.ScriptComponent;

import <string>;

import Framework;

export class ScriptComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Script"; };

    virtual void Start() {}
    virtual void Update(float deltaTime) {}
    virtual void OnDestroy() {}

    /*template<typename T>
    T* GetComponent() {
        if (entity) return entity->GetComponent<T>();
        return nullptr;
    }*/

    template<typename T>
    std::shared_ptr<T> GetComponent() {
        if (auto entityPtr = entity.lock()) return entityPtr->GetComponent<T>();
        return nullptr;
    }

    std::weak_ptr<ECS::Entity> entity = std::shared_ptr<ECS::Entity>(nullptr);
};
