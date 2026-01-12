export module Framework.ECS;

import Logger;
import Framework.Tools.ErrorCodes;

export import :Types;
export import :Component;
export import :Event;
export import :Entity;
export import :System;
export import :Coordinator;

namespace ECS
{
    // 全局访问器
    export inline Coordinator& GetCoordinator() {
        return Coordinator::GetInstance();
    }
} // namespace ECS