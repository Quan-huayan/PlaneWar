export module StarSurvivor.Systems.ScriptSystem;

import Framework;
import GameFramework.Components.ScriptComponent;

// 脚本系统
export class ScriptSystem : public ECS::System {
public:
    void Initialize() override {
        RequireComponent<ScriptComponent>();
    }
    
    void Start() {
        for (auto entity : GetEntities()) {
            for (auto script : ECS::GetCoordinator().GetAllDerivedComponents<ScriptComponent>(entity)) {
                if (auto entityPtr = ECS::GetCoordinator().GetEntity(entity);!entityPtr.expired()) {
                    script->entity = entityPtr;
                    script->StartOnce();    // 防双 Start（创建时 AddScriptComponent 已调过一次）
                }
            }
        }
    }
    
    void Update(float deltaTime) override {
        for (auto entity : GetEntities()) {
            for (auto script : ECS::GetCoordinator().GetAllDerivedComponents<ScriptComponent>(entity)) {
                script->Update(deltaTime);
            }
        }
    }
    
    void Shutdown() {
        for (auto entity : GetEntities()) {
            for (auto script : ECS::GetCoordinator().GetAllDerivedComponents<ScriptComponent>(entity)) {
                script->OnDestroy();
            }
        }
    }
};