// Screen.ixx — 运行时屏幕尺寸单一来源（逻辑像素）
// 叶模块（仅依赖 std）：GameApplication 写入（Initialize/Resize），
// Scene/游戏代码读取或监听（相机视口随缩放更新）；避免 GameApplication ↔ Scene 循环依赖
export module GameFramework.Screen;
import std;

export namespace Screen {
    // 屏幕尺寸（逻辑像素）
    export struct ScreenSize {
        float width = 0.0f;
        float height = 0.0f;
    };

    export using Listener = std::function<void(const ScreenSize&)>;
    export using ListenerID = std::uint64_t;
}

// 模块内部状态（模块链接 inline：导入方 TU 的引用经 COMDAT 合并为单一实例）
namespace Screen {
    struct State {
        ScreenSize size;
        std::unordered_map<ListenerID, Listener> listeners;
        ListenerID nextListenerId = 0;
    };

    inline State& GetState() {
        static State state;
        return state;
    }
}

export namespace Screen {
    // 设置屏幕尺寸并通知监听器（副本遍历，监听器内可安全注册/移除）
    export inline void SetScreenSize(float width, float height) {
        auto& state = GetState();
        if (state.size.width == width && state.size.height == height) return;
        state.size = {width, height};
        auto listeners = state.listeners;
        for (auto& [id, listener] : listeners) {
            if (listener) listener(state.size);
        }
    }

    // 获取当前屏幕尺寸（GameApplication::Initialize 在创建场景前设置）
    export inline ScreenSize GetScreenSize() {
        return GetState().size;
    }

    // 注册尺寸变化监听器，返回 ID（相机视口等按需跟随；场景销毁时移除）
    export inline ListenerID AddScreenSizeListener(Listener listener) {
        auto& state = GetState();
        ++state.nextListenerId;
        state.listeners[state.nextListenerId] = std::move(listener);
        return state.nextListenerId;
    }

    export inline void RemoveScreenSizeListener(ListenerID id) {
        GetState().listeners.erase(id);
    }
}
