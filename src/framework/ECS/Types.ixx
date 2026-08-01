export module Framework.ECS:Types;

import std;

namespace ECS {

// 组件ID类型
export using ComponentTypeID = std::uint32_t;
// 实体ID类型
export using EntityID = std::uint32_t;
// 系统ID类型
export using SystemTypeID = std::uint32_t;
// 事件ID类型
export using EventTypeID = std::uint32_t;

// 常量定义
export constexpr EntityID INVALID_ENTITY_ID = 0;
export constexpr EntityID INVALID_COMPONENT_TYPE_ID = 0xFFFFFFFF;
export constexpr EntityID INVALID_EVENT_TYPE_ID = 0xFFFFFFFF;
export constexpr ComponentTypeID MAX_COMPONENTS = 64;
export constexpr EntityID MAX_ENTITIES = 100000;
export constexpr EventTypeID MAX_EVENTS = 512;

}