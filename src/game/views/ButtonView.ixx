// ButtonView.ixx
export module StarSurvivor.Game.Views:ButtonView;

import Framework;
import Utils;
import :BaseView;

// 按钮视图基类
export class ButtonView : public BaseView {
public:
    virtual ~ButtonView() = default;
    
    // 鼠标按下事件处理
    void OnMousePress(int x, int y, int button) override {
        OnButtonClick(x, y, button);
    }
    
    // 鼠标进入事件处理
    void OnMouseEnter(int x, int y) override {
        OnButtonFocus(x, y);
    }
    
    // 鼠标离开事件处理
    void OnMouseLeave(int x, int y) override {
        OnButtonUnfocus(x, y);
    }
    
protected:
    // 按钮点击事件，由子类实现
    virtual void OnButtonClick(int x, int y, int button) = 0;
    
    // 按钮获得焦点事件，由子类实现
    virtual void OnButtonFocus(int x, int y) = 0;
    
    // 按钮失去焦点事件，由子类实现
    virtual void OnButtonUnfocus(int x, int y) = 0;
};
