// InputEvents.ixx — 通用输入事件（键鼠），从 StarSurvivor.Events 拆出
export module GameFramework.Input.Events;

import std;
import Framework.ECS;

// 按键事件
export class KeyPressEvent : public ECS::Event {
public:
    int keyCode;
    bool pressed;

    KeyPressEvent(int code, bool isPressed) : keyCode(code), pressed(isPressed) {}

    constexpr std::string GetName() const override { return "KeyPressEvent"; }
};

// 按键输入事件（按下再松开）
export class KeyInputEvent : public ECS::Event {
public:
    int keyCode;

    KeyInputEvent(int code) : keyCode(code) {}

    constexpr std::string GetName() const override { return "KeyInputEvent"; }
};

// 鼠标按下事件
export class MouseClickEvent : public ECS::Event {
public:
    int x;
    int y;
    int button;

    MouseClickEvent(int mouseX, int mouseY, int mouseButton) : x(mouseX), y(mouseY), button(mouseButton) {}

    constexpr std::string GetName() const override { return "MouseClickEvent"; }
};

export class MouseMoveEvent : public ECS::Event {
public:
    int x;
    int y;

    MouseMoveEvent(int mouseX, int mouseY) : x(mouseX), y(mouseY) {}

    constexpr std::string GetName() const override { return "MouseMoveEvent"; }
};

// 鼠标移入事件
export class MouseEnterEvent : public ECS::Event {
public:
    int x;
    int y;

    MouseEnterEvent(int mouseX, int mouseY) : x(mouseX), y(mouseY) {}

    constexpr std::string GetName() const override { return "MouseEnterEvent"; }
};

// 鼠标移出事件
export class MouseLeaveEvent : public ECS::Event {
public:
    int x;
    int y;

    MouseLeaveEvent(int mouseX, int mouseY) : x(mouseX), y(mouseY) {}

    constexpr std::string GetName() const override { return "MouseLeaveEvent"; }
};
