export module GameFramework.Components.ScriptComponent;

import std;

import Framework;

export class ScriptComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Script"; };

    // 身份钩子：脚本组件贡献 Script 位（实体签名 = 叶位 ∪ 基类贡献位，ScriptSystem 据此匹配）
    void AppendIdentityBits(ECS::ComponentSignature& sig) const override {
        sig.set(ECS::GetComponentTypeID<ScriptComponent>());
    }

    // StartOnce：防双 Start——GameObject::AddScriptComponent 创建时已调 Start 一次，
    // ScriptSystem 启动时统一再调一次；带标记只生效首次
    void StartOnce() {
        if (started) return;
        started = true;
        Start();
    }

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
    bool started = false;
};
