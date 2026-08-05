// ButtonView.ixx
export module GameFramework.UI.Views.ButtonView;
import GameFramework.UI.HUDState;

import std;

import Framework;
import Utils;
import GameFramework.UI.Views.BaseView;

// 按钮视图基类
export class ButtonView : public BaseView {
public:
    virtual ~ButtonView() = default;
    
    // 初始化按钮
    void Initialize() override {
        // 默认按钮大小
        if (size.width == 0 && size.height == 0) {
            size = {150.0f, 50.0f};
        }
    }
    
    // 渲染视图
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator, const HUDState& hudState) override {
        if (!context) return;
        
        // 绘制按钮背景
        ColorF bgColor = isFocused ? focusColor : normalColor;
        context->FillRectangle(RectF(position.x, position.y, position.x + size.width, position.y + size.height), bgColor);
        
        // 绘制按钮边框
        context->DrawRectangle(RectF(position.x, position.y, position.x + size.width, position.y + size.height), borderColor, 2.0f);
        
        // 绘制按钮文本
        if (!text.empty()) {
            // 计算文本位置（居中，用真实文本度量替代 text.length()*10 的近似）
            float textWidth = context->MeasureText(text, 16.0f);
            float textX = position.x + (size.width - textWidth) / 2;
            float textY = position.y + (size.height - 20.0f) / 2;
            context->DrawText(text, PointF(textX, textY), textColor, 16.0f);
        }
        
        // 渲染子视图
        BaseView::Render(context, coordinator, hudState);
    }
    
    // 鼠标按下事件处理
    bool OnMouseClick(float x, float y, int button) override {
        if (ContainsPoint(x, y)) {
            OnButtonClick(x, y, button);
            return true;
        }
        // ignore childs
    }
    
    // 鼠标进入事件处理
    void OnMouseEnter(float x, float y) override {
        if (ContainsPoint(x, y)) {
            isFocused = true;
            OnButtonFocus(x, y);
        }
        BaseView::OnMouseEnter(x, y);
    }
    
    // 鼠标离开事件处理
    void OnMouseLeave(float x, float y) override {
        if (!ContainsPoint(x, y)) {
            isFocused = false;
            OnButtonUnfocus(x, y);
        }
        BaseView::OnMouseLeave(x, y);
    }
    
    // 设置按钮文本
    void SetText(const std::wstring& text) {
        this->text = text;
    }
    
    // 设置按钮颜色
    void SetNormalColor(const ColorF& color) {
        normalColor = color;
    }
    
    void SetFocusColor(const ColorF& color) {
        focusColor = color;
    }
    
    void SetBorderColor(const ColorF& color) {
        borderColor = color;
    }
    
    void SetTextColor(const ColorF& color) {
        textColor = color;
    }
    
    // 设置点击回调
    void SetOnClickCallback(std::function<void()> callback) {
        onClickCallback = callback;
    }
    
    // 设置点击回调（别名方法，与BaseView的CreateButton方法对应）
    void SetOnClick(std::function<void()> callback) {
        onClickCallback = callback;
    }
    
protected:
    // 按钮点击事件，由子类实现
    virtual void OnButtonClick(float x, float y, int button) {
        if (onClickCallback) {
            onClickCallback();
        }
    }
    
    // 按钮获得焦点事件，由子类实现
    virtual void OnButtonFocus(float x, float y) {
        // 默认实现
    }
    
    // 按钮失去焦点事件，由子类实现
    virtual void OnButtonUnfocus(float x, float y) {
        // 默认实现
    }
    
    // 按钮状态
    bool isFocused = false;
    
    // 按钮文本
    std::wstring text;
    
    // 按钮颜色
    ColorF normalColor = ColorF::FromRGB(50, 50, 150);
    ColorF focusColor = ColorF::FromRGB(70, 70, 190);
    ColorF borderColor = ColorF::FromRGB(100, 100, 255);
    ColorF textColor = ColorF::FromRGB(255, 255, 255);
    
    // 点击回调
    std::function<void()> onClickCallback;
};

// 工具方法：创建按钮视图
export std::shared_ptr<ButtonView> CreateButton(const std::wstring& text, const PointF& position, 
                                               const SizeF& size = SizeF(150.0f, 50.0f),
                                               std::function<void()> onClick = nullptr) {
    auto button = std::make_shared<ButtonView>();
    button->SetText(text);
    button->SetPosition(position);
    button->SetSize(size);
    button->SetOnClickCallback(onClick);
    return button;
}
