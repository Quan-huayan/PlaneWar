// ErrorCodes.ixx
module;

#include "pch.h"

export module Framework:ErrorCodes;

// 错误码定义
export enum class ErrorCode {
    // 成功
    Success = 0,
    
    // 通用错误
    UnknownError,
    InvalidArgument,
    NullPointer,
    OutOfBounds,
    
    // 组件相关错误
    ComponentRegistrationFailed,
    ComponentTypeNotFound,
    ComponentAddFailed,
    ComponentRemoveFailed,
    ComponentGetFailed,
    
    // 实体相关错误
    EntityInvalid,
    EntityCreationFailed,
    EntityDestructionFailed,
    
    // 系统相关错误
    SystemRegistrationFailed,
    SystemInitializationFailed,
    SystemUpdateFailed,
    
    // 事件相关错误
    EventSubscriptionFailed,
    EventUnsubscriptionFailed,
    EventCreationFailed,
    EventEmissionFailed,
    EventProcessingFailed,
    
    // 资源相关错误
    ResourceLoadFailed,
    ResourceNotFound,
    ResourceCreationFailed,
    
    // 图形相关错误
    GraphicsInitializationFailed,
    GraphicsRenderFailed,
    
    // 配置相关错误
    ConfigLoadFailed,
    ConfigParseFailed,
    ConfigValueNotFound,
};

// 错误码转字符串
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
