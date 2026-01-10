module StarSurvivor.Components.CollisionComponent;

// CollisionComponent definitions

bool CollisionComponent::CheckCollision(const CollisionComponent& other) const {
    if (shapeType == ShapeType::Rectangle && other.shapeType == ShapeType::Rectangle) {
        RectF rect1 = GetWorldRect();
        RectF rect2 = other.GetWorldRect();
        return !(rect1.right < rect2.left || rect1.left > rect2.right || rect1.bottom < rect2.top || rect1.top > rect2.bottom);
    }
    return false;
}

