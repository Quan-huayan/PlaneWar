// NodeComponent.ixx

export module GameFramework.Components.NodeComponent;

import std;

import Framework;

// 节点关系组件
export class NodeComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Node"; }
    void SetParent(ECS::EntityID parentID);
    void AddChild(ECS::EntityID childID);
    void RemoveChild(ECS::EntityID childID);
    ECS::EntityID GetParent() const;
    const std::vector<ECS::EntityID>& GetChildren() const;
    
private:
    ECS::EntityID parentID = ECS::INVALID_ENTITY_ID;
    std::vector<ECS::EntityID> children;
};