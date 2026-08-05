module;


#ifdef INPUT_SYSTEM_LOG
#define INPUT_SYSTEM_LogTrace(msg) INPUT_SYSTEM_LogTrace(msg)
#else
#define INPUT_SYSTEM_LogTrace(msg)
#endif

export module GameFramework.InputSystem;


import Logger;
import Utils;
import Framework;
import GameFramework.Input.Events;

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
    // 回调注册 ID（Subscribe 返回；用于组件析构时精确取消，避免悬挂 this）
    using CallbackID = std::uint64_t;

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
    }
    
    // 订阅按键事件（返回注册 ID，组件析构时应调用 UnsubscribeKeyPressEvent 取消，避免悬挂 this）
    CallbackID SubscribeToKeyPressEvent(KeyPressEventCallback callback) {
        CallbackID id = nextCallbackID++;
        keyPressCallbacks.push_back({id, std::move(callback)});
        return id;
    }

    // 按注册 ID 取消按键事件订阅
    void UnsubscribeKeyPressEvent(CallbackID id) {
        if (id == 0) return;
        std::erase_if(keyPressCallbacks, [id](const auto& entry) { return entry.id == id; });
    }

    // 订阅按键输入事件
    void SubscribeToKeyInputEvent(KeyInputEventCallback callback) {
        keyInputCallbacks.push_back(std::move(callback));
    }

    // 触发按键事件（复制列表再分发：回调内可能取消订阅，如组件析构）
    void TriggerKeyPressEvent(int keyCode, bool pressed) {
        auto callbacks = keyPressCallbacks;
        for (auto& [id, cb] : callbacks) {
            cb(keyCode, pressed);
        }
    }

    // 触发按键输入事件
    void TriggerKeyInputEvent(int keyCode) {
        auto callbacks = keyInputCallbacks; // 复制：回调内可能修改订阅表
        bool tagContinue = true;
        for (auto& cb : callbacks) {
            tagContinue &= cb(keyCode);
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
        INPUT_SYSTEM_LogTrace("Key Down: " + std::to_string(keyCode));
        SetKeyState(keyCode, true);
        // 触发按键事件
        ECS::GetCoordinator().GetEventManager().Emit<KeyPressEvent>(ECS::INVALID_ENTITY_ID, keyCode, true);
    }

    void OnKeyUp(int keyCode) {
        INPUT_SYSTEM_LogTrace("Key Up: " + std::to_string(keyCode));
        SetKeyState(keyCode, false);
        // 触发按键事件
        ECS::GetCoordinator().GetEventManager().Emit<KeyPressEvent>(ECS::INVALID_ENTITY_ID, keyCode, false);
    }

    void OnMouseMove(int x, int y) {
        SetMousePosition(static_cast<float>(x), static_cast<float>(y));
        ECS::GetCoordinator().GetEventManager().Emit<MouseMoveEvent>(ECS::INVALID_ENTITY_ID, x, y);
    }

    void OnMouseDown(int x, int y, int button) {
        INPUT_SYSTEM_LogTrace("Mouse Button Down: " + std::to_string(button) + " at (" + std::to_string(x) + ", " + std::to_string(y) + ")");
        SetMousePosition(static_cast<float>(x), static_cast<float>(y));
        // 触发鼠标单击事件
        if(inputState.mouse.buttons[button] != true) ECS::GetCoordinator().GetEventManager().Emit<MouseClickEvent>(ECS::INVALID_ENTITY_ID, x, y, button);
        SetMouseButton(button, true);
    }

    void OnMouseUp(int x, int y, int button) {
        INPUT_SYSTEM_LogTrace("Mouse Button Up: " + std::to_string(button) + " at (" + std::to_string(x) + ", " + std::to_string(y) + ")");
        SetMousePosition(static_cast<float>(x), static_cast<float>(y));
        SetMouseButton(button, false);
    }

   
private:
    void UpdateKeyStates() {
        for (auto& pair : inputState.keys) {
            pair.second.justPressed = false;
            pair.second.justReleased = false;
        }
    }
    
    InputState inputState;
    struct KeyPressEntry { CallbackID id; KeyPressEventCallback callback; };
    std::vector<KeyPressEntry> keyPressCallbacks;
    std::vector<KeyInputEventCallback> keyInputCallbacks;
    std::unordered_set<int> pressedKeys;
    CallbackID nextCallbackID = 1;

};