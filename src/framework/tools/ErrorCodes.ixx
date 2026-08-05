// ErrorCodes.ixx
module;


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
    // 静态查找表：新增错误码只需在表中加一行（扩展不依赖 switch 分支）
    static const std::unordered_map<ErrorCode, const char*> kErrorMessages = {
        {ErrorCode::Success, "Success"},
        {ErrorCode::UnknownError, "Unknown Error"},
        {ErrorCode::InvalidArgument, "Invalid Argument"},
        {ErrorCode::NullPointer, "Null Pointer"},
        {ErrorCode::OutOfBounds, "Out of Bounds"},
        {ErrorCode::ComponentRegistrationFailed, "Component Registration Failed"},
        {ErrorCode::ComponentTypeNotFound, "Component Type Not Found"},
        {ErrorCode::ComponentAddFailed, "Component Add Failed"},
        {ErrorCode::ComponentRemoveFailed, "Component Remove Failed"},
        {ErrorCode::ComponentGetFailed, "Component Get Failed"},
        {ErrorCode::EntityInvalid, "Entity Invalid"},
        {ErrorCode::EntityCreationFailed, "Entity Creation Failed"},
        {ErrorCode::EntityDestructionFailed, "Entity Destruction Failed"},
        {ErrorCode::SystemRegistrationFailed, "System Registration Failed"},
        {ErrorCode::SystemInitializationFailed, "System Initialization Failed"},
        {ErrorCode::SystemUpdateFailed, "System Update Failed"},
        {ErrorCode::EventSubscriptionFailed, "Event Subscription Failed"},
        {ErrorCode::EventUnsubscriptionFailed, "Event Unsubscription Failed"},
        {ErrorCode::EventCreationFailed, "Event Creation Failed"},
        {ErrorCode::EventEmissionFailed, "Event Emission Failed"},
        {ErrorCode::EventProcessingFailed, "Event Processing Failed"},
        {ErrorCode::ResourceLoadFailed, "Resource Load Failed"},
        {ErrorCode::ResourceNotFound, "Resource Not Found"},
        {ErrorCode::ResourceCreationFailed, "Resource Creation Failed"},
        {ErrorCode::GraphicsInitializationFailed, "Graphics Initialization Failed"},
        {ErrorCode::GraphicsRenderFailed, "Graphics Render Failed"},
        {ErrorCode::ConfigLoadFailed, "Config Load Failed"},
        {ErrorCode::ConfigParseFailed, "Config Parse Failed"},
        {ErrorCode::ConfigValueNotFound, "Config Value Not Found"}
    };
    auto it = kErrorMessages.find(code);
    return it != kErrorMessages.end() ? it->second : "Unknown Error";
}
