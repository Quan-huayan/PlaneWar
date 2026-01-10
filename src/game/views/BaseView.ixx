// BaseView.ixx
export module StarSurvivor.Game.Views:BaseView;

import Framework;
import Utils;

// 视图基类
export class BaseView {
public:
    virtual ~BaseView() = default;
    
    // 初始化视图
    virtual void Initialize() {}
    
    // 渲染视图
    virtual void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) = 0;
    
    // 更新视图
    virtual void Update(float deltaTime) {}
    
    // 显示视图
    virtual void Show(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) {
        Render(context, coordinator);
    }
    
    // 隐藏视图
    virtual void Hide() {}
    
    // 检查视图是否可见
    bool IsVisible() const { return visible; }
    
    // 设置视图可见性
    void SetVisible(bool visible) { this->visible = visible; }
    
    // 获取视图位置
    PointF GetPosition() const { return position; }
    
    // 设置视图位置
    void SetPosition(const PointF& pos) { position = pos; }
    
    // 获取视图大小
    SizeF GetSize() const { return size; }
    
    // 设置视图大小
    void SetSize(const SizeF& s) { size = s; }
    
    // 检查点是否在视图内
    bool ContainsPoint(int x, int y) const {
        return x >= position.x && x <= position.x + size.width &&
               y >= position.y && y <= position.y + size.height;
    }
    
    // 鼠标事件处理方法
    virtual void OnMousePress(int x, int y, int button) {}
    virtual void OnMouseEnter(int x, int y) {}
    virtual void OnMouseLeave(int x, int y) {}
    
protected:
    bool visible = true;
    PointF position = {0.0f, 0.0f};
    SizeF size = {0.0f, 0.0f};
};

