export module StarSurvivor.Systems.ScriptSystem;

import Framework;
import StarSurvivor.Components.ScriptComponent;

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
                    script->Start();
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