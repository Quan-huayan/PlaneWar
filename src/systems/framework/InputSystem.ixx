module;

#include "macros.h"

#ifdef INPUT_SYSTEM_LOG
#define INPUT_SYSTEM_LOG_TRACE(msg) INPUT_SYSTEM_LOG_TRACE(msg)
#else
#define INPUT_SYSTEM_LOG_TRACE(msg)
#endif

export module StarSurvivor.Systems.InputSystem;

import <unordered_map>;
import Logger;
import Utils;
import Framework;
import StarSurvivor.Events;
import StarSurvivor.Components.PlayerShipComponent;
import StarSurvivor.Components.PropertyComponent;

// 输入系统
export class InputSystem : public ECS::System {
public:
    struct InputState {
        struct MouseState {
            PointF position;
            bool buttons[3] = {false, false, false};
        };
        
        struct KeyState {
            bool pressed = false;
            bool justPressed = false;
            bool justReleased = false;
        };
        
        MouseState mouse;
        std::unordered_map<int, KeyState> keys;
    };

    // 事件回调类型
    using KeyPressEventCallback = std::function<void(int, bool)>;
    using KeyInputEventCallback = std::function<bool(int)>;

    void Initialize() override
    {
        eventManager->Subscribe<KeyPressEvent>(
            [this](ECS::EntityID entityID, std::shared_ptr<KeyPressEvent> event)
            {
                this->HandleKeyPressEvent(event);
            }
        );
        eventManager->Subscribe<KeyInputEvent>(
            [this](ECS::EntityID entityID, std::shared_ptr<KeyInputEvent> event)
            {
                this->HandleKeyInputEvent(event);
            }
        );
    }
    
    void Update(float deltaTime) override {
        // 更新输入状态
        UpdateKeyStates();
        CheckCheat();
    }
    
    // 订阅按键事件
    void SubscribeToKeyPressEvent(KeyPressEventCallback callback) {
        keyPressCallbacks.push_back(callback);
    }
    
    // 订阅按键输入事件
    void SubscribeToKeyInputEvent(KeyInputEventCallback callback) {
        keyInputCallbacks.push_back(callback);
    }
    
    // 触发按键事件
    void TriggerKeyPressEvent(int keyCode, bool pressed) {
        for (auto& callback : keyPressCallbacks) {
            callback(keyCode, pressed);
        }
    }
    
    // 触发按键输入事件
    void TriggerKeyInputEvent(int keyCode) {
        bool tagContinue = true;
        for (auto& callback : keyInputCallbacks) {
            tagContinue &= callback(keyCode);
            if(!tagContinue) break;
        }
    }

    void HandleKeyPressEvent(std::shared_ptr<KeyPressEvent> event)
    {
        int keyCode = event->keyCode;
        bool pressed = event->pressed;
        
        // 触发原始的按键事件
        TriggerKeyPressEvent(keyCode, pressed);
        
        // 处理按键输入事件（按下再松开）
        if (pressed) {
            // 记录按键按下
            pressedKeys.insert(keyCode);
        } else {
            // 检查按键是否之前被按下过
            if (pressedKeys.find(keyCode) != pressedKeys.end()) {
                // 触发按键输入事件
                eventManager -> Emit<KeyInputEvent>(0,keyCode);
                // 从按下集合中移除
                pressedKeys.erase(keyCode);
            }
        }
    }

    void HandleKeyInputEvent(std::shared_ptr<KeyInputEvent> event)
    {
        TriggerKeyInputEvent(event->keyCode);
    }
    
    void SetKeyState(int keyCode, bool pressed) {
        auto& key = inputState.keys[keyCode];
        key.justPressed = pressed && !key.pressed;
        key.justReleased = !pressed && key.pressed;
        key.pressed = pressed;
    }
    
    void SetMousePosition(float x, float y) {
        inputState.mouse.position = PointF(x, y);
    }
    
    void SetMouseButton(int button, bool pressed) {
        if (button >= 0 && button < 3) {
            inputState.mouse.buttons[button] = pressed;
        }
    }
    
    bool GetKey(int keyCode) const {
        auto it = inputState.keys.find(keyCode);
        if (it != inputState.keys.end()) {
            return it->second.pressed;
        }
        return false;
    }
    
    bool GetKeyDown(int keyCode) const {
        auto it = inputState.keys.find(keyCode);
        if (it != inputState.keys.end()) {
            return it->second.justPressed;
        }
        return false;
    }
    
    bool GetKeyUp(int keyCode) const {
        auto it = inputState.keys.find(keyCode);
        if (it != inputState.keys.end()) {
            return it->second.justReleased;
        }
        return false;
    }
    
    PointF GetMousePosition() const {
        return inputState.mouse.position;
    }
    
    bool GetMouseButton(int button) const {
        if (button >= 0 && button < 3) {
            return inputState.mouse.buttons[button];
        }
        return false;
    }

    void OnKeyDown(int keyCode) {
        INPUT_SYSTEM_LOG_TRACE("Key Down: " + std::to_string(keyCode));
        SetKeyState(keyCode, true);
        // 触发按键事件
        ECS::GetCoordinator().GetEventManager().Emit<KeyPressEvent>(ECS::INVALID_ENTITY_ID, keyCode, true);
    }

    void OnKeyUp(int keyCode) {
        INPUT_SYSTEM_LOG_TRACE("Key Up: " + std::to_string(keyCode));
        SetKeyState(keyCode, false);
        // 触发按键事件
        ECS::GetCoordinator().GetEventManager().Emit<KeyPressEvent>(ECS::INVALID_ENTITY_ID, keyCode, false);
    }

    void OnMouseMove(int x, int y) {
        SetMousePosition(static_cast<float>(x), static_cast<float>(y));
        ECS::GetCoordinator().GetEventManager().Emit<MouseMoveEvent>(ECS::INVALID_ENTITY_ID, x, y);
    }

    void OnMouseDown(int x, int y, int button) {
        INPUT_SYSTEM_LOG_TRACE("Mouse Button Down: " + std::to_string(button) + " at (" + std::to_string(x) + ", " + std::to_string(y) + ")");
        SetMousePosition(static_cast<float>(x), static_cast<float>(y));
        // 触发鼠标单击事件
        if(inputState.mouse.buttons[button] != true) ECS::GetCoordinator().GetEventManager().Emit<MouseClickEvent>(ECS::INVALID_ENTITY_ID, x, y, button);
        SetMouseButton(button, true);
    }

    void OnMouseUp(int x, int y, int button) {
        INPUT_SYSTEM_LOG_TRACE("Mouse Button Up: " + std::to_string(button) + " at (" + std::to_string(x) + ", " + std::to_string(y) + ")");
        SetMousePosition(static_cast<float>(x), static_cast<float>(y));
        SetMouseButton(button, false);
    }

    void CheckCheat()
    {
        if(tagCheat == 0)
        {
            if(GetKey('A') && GetKey('W') && GetKey('S') && GetKey('D'))
            {
                tagCheat = 1;
            }
            else tagCheat = 0;
        }
        else if(tagCheat == 1)
        {
            if(GetKey('H') && GetKey('J') && GetKey('K'))
            {
                tagCheat = 2;
            }
            else tagCheat = 1;
        }
        else if(tagCheat == 2)
        {
            if(GetKey('A'))
            {
                auto players = ECS::GetCoordinator().GetEntitiesWithComponents<PlayerShipComponent>();
                auto player = players[0];
                auto property = ECS::GetCoordinator().GetComponent<PropertyComponent>(player);
                property->SetMaxValue(PropertyType::Health, 114514);
                property->SetCurrentValue(PropertyType::Health, 114514);
            }   
        }
    }
    
private:
    void UpdateKeyStates() {
        for (auto& pair : inputState.keys) {
            pair.second.justPressed = false;
            pair.second.justReleased = false;
        }
    }
    
    InputState inputState;
    std::vector<KeyPressEventCallback> keyPressCallbacks;
    std::vector<KeyInputEventCallback> keyInputCallbacks;
    std::unordered_set<int> pressedKeys;

    int tagCheat = 0;
};