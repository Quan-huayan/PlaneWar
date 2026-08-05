// NodeComponent.cpp
module GameFramework.Components.NodeComponent;

// 节点关系组件

void NodeComponent::SetParent(ECS::EntityID parentID) {
    if (parentID == this->parentID) return;
    
    // 从旧父节点移除
    if (auto oldParent = ECS::GetCoordinator().GetEntity(parentID).lock()) {
        if (auto oldNode = oldParent->GetComponent<NodeComponent>()) {
            oldNode->RemoveChild(entityID);
        }
    }
    
    // 设置新父节点
    this->parentID = parentID;
    
    if (parentID != ECS::INVALID_ENTITY_ID) {
        if (auto newParent = ECS::GetCoordinator().GetEntity(parentID).lock()) {
            if (auto newNode = newParent->GetComponent<NodeComponent>()) {
                newNode->AddChild(entityID);
            }
        }
    }
}

void NodeComponent::AddChild(ECS::EntityID childID) {
    if (std::find(children.begin(), children.end(), childID) == children.end()) {
        children.push_back(childID);
    }
}

void NodeComponent::RemoveChild(ECS::EntityID childID) {
    auto it = std::find(children.begin(), children.end(), childID);
    if (it != children.end()) {
        children.erase(it);
    }
}

ECS::EntityID NodeComponent::GetParent() const { return parentID; }
const std::vector<ECS::EntityID>& NodeComponent::GetChildren() const { return children; }