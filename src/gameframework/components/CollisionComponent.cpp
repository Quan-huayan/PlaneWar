module GameFramework.Components.CollisionComponent;

// CollisionComponent definitions

bool CollisionComponent::CheckCollision(const CollisionComponent& other) const {
    // 矩形与矩形碰撞
    if (shapeType == ShapeType::Rectangle && other.shapeType == ShapeType::Rectangle) {
        return CheckRectangleRectangleCollision(*this, other);
    }
    // 圆形与圆形碰撞
    else if (shapeType == ShapeType::Circle && other.shapeType == ShapeType::Circle) {
        return CheckCircleCircleCollision(*this, other);
    }
    // 矩形与圆形碰撞
    else if (shapeType == ShapeType::Rectangle && other.shapeType == ShapeType::Circle) {
        return CheckRectangleCircleCollision(*this, other);
    }
    // 圆形与矩形碰撞
    else if (shapeType == ShapeType::Circle && other.shapeType == ShapeType::Rectangle) {
        return CheckRectangleCircleCollision(other, *this);
    }
    // 多边形碰撞暂未实现
    return false;
}

// 归一化向量
PointF NormalizeVector(const PointF& vector) {
    float length = std::sqrt(vector.x * vector.x + vector.y * vector.y);
    if (length < 0.0001f) {
        return PointF(0, 0);
    }
    return PointF(vector.x / length, vector.y / length);
}

// 矩形与矩形碰撞检测
bool CollisionComponent::CheckRectangleRectangleCollision(const CollisionComponent& rect1, const CollisionComponent& rect2) {
    // 使用OBB碰撞检测
    std::vector<PointF> obb1 = rect1.GetWorldOBB();
    std::vector<PointF> obb2 = rect2.GetWorldOBB();
    
    // 分离轴定理
    std::vector<PointF> axes;
    
    // 为第一个OBB添加轴
    for (size_t i = 0; i < obb1.size(); i++) {
        PointF edge = obb1[(i + 1) % obb1.size()] - obb1[i];
        PointF axis(-edge.y, edge.x); // 垂直于边的轴
        axis = NormalizeVector(axis); // 归一化
        if (axis.x != 0 || axis.y != 0) {
            axes.push_back(axis);
        }
    }
    
    // 为第二个OBB添加轴
    for (size_t i = 0; i < obb2.size(); i++) {
        PointF edge = obb2[(i + 1) % obb2.size()] - obb2[i];
        PointF axis(-edge.y, edge.x); // 垂直于边的轴
        axis = NormalizeVector(axis); // 归一化
        if (axis.x != 0 || axis.y != 0) {
            axes.push_back(axis);
        }
    }
    
    // 检查所有轴
    for (const auto& axis : axes) {
        float min1, max1, min2, max2;
        
        // 投影第一个OBB到轴上
        min1 = max1 = axis.Dot(obb1[0]);
        for (size_t i = 1; i < obb1.size(); i++) {
            float projection = axis.Dot(obb1[i]);
            min1 = std::min(min1, projection);
            max1 = std::max(max1, projection);
        }
        
        // 投影第二个OBB到轴上
        min2 = max2 = axis.Dot(obb2[0]);
        for (size_t i = 1; i < obb2.size(); i++) {
            float projection = axis.Dot(obb2[i]);
            min2 = std::min(min2, projection);
            max2 = std::max(max2, projection);
        }
        
        // 检查是否分离
        if (max1 < min2 || max2 < min1) {
            return false;
        }
    }
    
    return true;
}

// 圆形与圆形碰撞检测
bool CollisionComponent::CheckCircleCircleCollision(const CollisionComponent& circle1, const CollisionComponent& circle2) {
    PointF pos1 = circle1.transform ? circle1.transform->position : PointF(0, 0);
    PointF pos2 = circle2.transform ? circle2.transform->position : PointF(0, 0);
    
    // 计算两圆心距离
    float dx = pos1.x - pos2.x;
    float dy = pos1.y - pos2.y;
    float distanceSquared = dx * dx + dy * dy;
    
    // 计算两圆半径之和的平方
    float radiusSum = circle1.radius + circle2.radius;
    float radiusSumSquared = radiusSum * radiusSum;
    
    // 检查碰撞
    return distanceSquared <= radiusSumSquared;
}

// 矩形与圆形碰撞检测
bool CollisionComponent::CheckRectangleCircleCollision(const CollisionComponent& rect, const CollisionComponent& circle) {
    PointF circlePos = circle.transform ? circle.transform->position : PointF(0, 0);
    
    // 获取矩形的OBB
    std::vector<PointF> obb = rect.GetWorldOBB();
    if (obb.size() < 4) {
        return false;
    }
    
    // 计算矩形的边界
    float rectMinX = std::min({obb[0].x, obb[1].x, obb[2].x, obb[3].x});
    float rectMaxX = std::max({obb[0].x, obb[1].x, obb[2].x, obb[3].x});
    float rectMinY = std::min({obb[0].y, obb[1].y, obb[2].y, obb[3].y});
    float rectMaxY = std::max({obb[0].y, obb[1].y, obb[2].y, obb[3].y});
    
    // 找到矩形上离圆心最近的点
    float closestX = std::max(rectMinX, std::min(circlePos.x, rectMaxX));
    float closestY = std::max(rectMinY, std::min(circlePos.y, rectMaxY));
    
    // 计算最近点到圆心的距离
    float dx = circlePos.x - closestX;
    float dy = circlePos.y - closestY;
    float distanceSquared = dx * dx + dy * dy;
    
    // 检查碰撞
    float radiusSquared = circle.radius * circle.radius;
    return distanceSquared <= radiusSquared;
}

