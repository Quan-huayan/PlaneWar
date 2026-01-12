// BaseView.ixx
export module StarSurvivor.Game.Views.BaseView;

import Framework;
import Utils;
import <vector>;
import <memory>;

// 视图基类
export class BaseView {
public:
    virtual ~BaseView() = default;
    
    // 初始化视图
    virtual void Initialize() {}
    
    // 渲染视图
    virtual void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) {
        for (auto child : children) {
            if (child->IsVisible())
                child->Render(context, coordinator);
        }
    }
    
    // 更新视图
    virtual void Update(float deltaTime) {}
    
    // 显示视图
    virtual void Show(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) {
        Render(context, coordinator);
    }
    
    // 隐藏视图
    virtual void Hide() { SetVisible(false); }
    
    // 检查视图是否可见
    bool IsVisible() const { return visible; }
    
    // 设置视图可见性
    void SetVisible(bool visible) { 
        this->visible = visible; 
        // 不再强制设置子视图的可见性，让子视图可以独立控制
    }
    
    // 获取视图位置
    PointF GetPosition() const { return position; }
    
    // 设置视图位置
    void SetPosition(const PointF& pos) { position = pos; }
    
    // 获取视图大小
    SizeF GetSize() const { return size; }
    
    // 设置视图大小
    void SetSize(const SizeF& s) { size = s; }
    
    // 检查点是否在视图内
    bool ContainsPoint(float x, float y) const {
        return x >= position.x && x <= position.x + size.width &&
               y >= position.y && y <= position.y + size.height;
    }
    
    // 鼠标事件处理方法
    virtual bool OnMouseClick(float x, float y, int button) {
        bool tag = false;
        if(!IsVisible()) return tag;
        // 传递鼠标事件给子视图
        for (auto& child : children) {
            if (child->IsVisible() && child->ContainsPoint(x, y)) {
                tag |= child->OnMouseClick(x, y, button);
                break;
            }
        }
        return tag;
    }
    
    virtual void OnMouseEnter(float x, float y) {
        // 传递鼠标事件给子视图
        for (auto& child : children) {
            if (child->IsVisible() && child->ContainsPoint(x, y)) {
                child->OnMouseEnter(x, y);
                break;
            }
        }
    }
    
    virtual void OnMouseLeave(float x, float y) {
        // 传递鼠标事件给子视图
        for (auto& child : children) {
            if (child->IsVisible() && child->ContainsPoint(x, y)) {
                child->OnMouseLeave(x, y);
                break;
            }
        }
    }
    
    // 窗口大小变化处理
    virtual void Resize(int width, int height) {
        SetSize({static_cast<float>(width), static_cast<float>(height)});
    }
    
    // 子视图管理
    void AddChild(std::shared_ptr<BaseView> child) {
        children.push_back(child);
        child->Initialize();
    }
    
    void RemoveChild(std::shared_ptr<BaseView> child) {
        auto it = std::remove(children.begin(), children.end(), child);
        if (it != children.end()) {
            children.erase(it);
        }
    }
    
    void ClearChildren() {
        children.clear();
    }
    
    const std::vector<std::shared_ptr<BaseView>>& GetChildren() const {
        return children;
    }
    
protected:
    bool visible = true;
    PointF position = {0.0f, 0.0f};
    SizeF size = {0.0f, 0.0f};
    std::vector<std::shared_ptr<BaseView>> children;
};
