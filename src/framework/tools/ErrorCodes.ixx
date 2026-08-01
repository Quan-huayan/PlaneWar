// ErrorCodes.ixx
module;

#include "macros.h"

export module Framework.Tools.ErrorCodes;

import std;

/// <summary>
/// 错误码枚举，定义了系统中可能出现的各种错误类型
/// </summary>
export enum class ErrorCode {
    // 成功
    Success = 0,
    
    // 通用错误
    UnknownError,      ///< 未知错误
    InvalidArgument,   ///< 无效参数
    NullPointer,       ///< 空指针
    OutOfBounds,       ///< 越界访问
    
    // 组件相关错误
    ComponentRegistrationFailed, ///< 组件注册失败
    ComponentTypeNotFound,       ///< 组件类型未找到
    ComponentAddFailed,          ///< 组件添加失败
    ComponentRemoveFailed,       ///< 组件移除失败
    ComponentGetFailed,          ///< 组件获取失败
    
    // 实体相关错误
    EntityInvalid,               ///< 无效实体
    EntityCreationFailed,        ///< 实体创建失败
    EntityDestructionFailed,     ///< 实体销毁失败
    
    // 系统相关错误
    SystemRegistrationFailed,    ///< 系统注册失败
    SystemInitializationFailed,  ///< 系统初始化失败
    SystemUpdateFailed,          ///< 系统更新失败
    
    // 事件相关错误
    EventSubscriptionFailed,     ///< 事件订阅失败
    EventUnsubscriptionFailed,   ///< 事件取消订阅失败
    EventCreationFailed,         ///< 事件创建失败
    EventEmissionFailed,         ///< 事件发送失败
    EventProcessingFailed,       ///< 事件处理失败
    
    // 资源相关错误
    ResourceLoadFailed,          ///< 资源加载失败
    ResourceNotFound,            ///< 资源未找到
    ResourceCreationFailed,      ///< 资源创建失败
    
    // 图形相关错误
    GraphicsInitializationFailed, ///< 图形初始化失败
    GraphicsRenderFailed,         ///< 图形渲染失败
    
    // 配置相关错误
    ConfigLoadFailed,             ///< 配置加载失败
    ConfigParseFailed,            ///< 配置解析失败
    ConfigValueNotFound,          ///< 配置值未找到
};

/// <summary>
/// 将错误码转换为可读的字符串
/// </summary>
/// <param name="code">错误码</param>
/// <returns>错误信息字符串</returns>
export inline std::string ErrorCodeToString(ErrorCode code) {
    switch (code) {
    case ErrorCode::Success: return "Success";
    case ErrorCode::UnknownError: return "Unknown Error";
    case ErrorCode::InvalidArgument: return "Invalid Argument";
    case ErrorCode::NullPointer: return "Null Pointer";
    case ErrorCode::OutOfBounds: return "Out of Bounds";
    case ErrorCode::ComponentRegistrationFailed: return "Component Registration Failed";
    case ErrorCode::ComponentTypeNotFound: return "Component Type Not Found";
    case ErrorCode::ComponentAddFailed: return "Component Add Failed";
    case ErrorCode::ComponentRemoveFailed: return "Component Remove Failed";
    case ErrorCode::ComponentGetFailed: return "Component Get Failed";
    case ErrorCode::EntityInvalid: return "Entity Invalid";
    case ErrorCode::EntityCreationFailed: return "Entity Creation Failed";
    case ErrorCode::EntityDestructionFailed: return "Entity Destruction Failed";
    case ErrorCode::SystemRegistrationFailed: return "System Registration Failed";
    case ErrorCode::SystemInitializationFailed: return "System Initialization Failed";
    case ErrorCode::SystemUpdateFailed: return "System Update Failed";
    case ErrorCode::EventSubscriptionFailed: return "Event Subscription Failed";
    case ErrorCode::EventUnsubscriptionFailed: return "Event Unsubscription Failed";
    case ErrorCode::EventCreationFailed: return "Event Creation Failed";
    case ErrorCode::EventEmissionFailed: return "Event Emission Failed";
    case ErrorCode::EventProcessingFailed: return "Event Processing Failed";
    case ErrorCode::ResourceLoadFailed: return "Resource Load Failed";
    case ErrorCode::ResourceNotFound: return "Resource Not Found";
    case ErrorCode::ResourceCreationFailed: return "Resource Creation Failed";
    case ErrorCode::GraphicsInitializationFailed: return "Graphics Initialization Failed";
    case ErrorCode::GraphicsRenderFailed: return "Graphics Render Failed";
    case ErrorCode::ConfigLoadFailed: return "Config Load Failed";
    case ErrorCode::ConfigParseFailed: return "Config Parse Failed";
    case ErrorCode::ConfigValueNotFound: return "Config Value Not Found";
    default: return "Unknown Error";
    }
}
