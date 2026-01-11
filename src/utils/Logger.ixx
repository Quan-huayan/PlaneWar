// src/Core/Utils/Logger.h
export module Logger;

import <string>;
import <mutex>;
import <memory>;
import <thread>;
import <chrono>;
import <iomanip>;
import <sstream>;
import <vector>;
import <functional>;
import <iostream>;
import <cstdio>;
import <filesystem>;

import Utils;

// 日志级别
export enum class LogLevel {
    Trace,      // 详细跟踪信息
    Debug,      // 调试信息
    Info,       // 一般信息
    Warning,    // 警告信息
    Error,      // 错误信息
    Fatal       // 致命错误
};

// 日志消息结构
export struct LogMessage {
    std::chrono::system_clock::time_point timestamp;
    LogLevel level;
    std::string message;
    std::string sourceFile;
    int sourceLine;
    std::thread::id threadId;
    
    // 转换为字符串
    std::string ToString(bool includeThreadId = true) const;
};

// 日志输出目标接口
export class ILogSink {
public:
    virtual ~ILogSink() = default;
    virtual void Write(const LogMessage& message) = 0;
    virtual void Flush() = 0;
};

// 控制台日志输出
export class ConsoleLogSink : public ILogSink {
public:
    void Write(const LogMessage& message) override;
    void Flush() override { std::cout.flush(); }
    
private:
    std::mutex mutex_;
};

// 文件日志输出
export class FileLogSink : public ILogSink {
public:
    explicit FileLogSink(const std::string& filePath);
    ~FileLogSink();
    
    void Write(const LogMessage& message) override;
    void Flush() override;
    
private:
    std::string filePath_;
    FILE* fileStream_ = nullptr;
    std::mutex mutex_;
};

// 滚动文件日志输出（按大小或时间滚动）
export class RollingFileLogSink : public ILogSink {
public:
    RollingFileLogSink(const std::string& basePath, size_t maxFileSize, int maxFiles);
    ~RollingFileLogSink();
    
    void Write(const LogMessage& message) override;
    void Flush() override;
    
private:
    void RollFileIfNeeded();
    std::string GetCurrentFileName() const;
    
    std::string basePath_;
    size_t maxFileSize_;
    int maxFiles_;
    FILE* fileStream_ = nullptr;
    std::mutex mutex_;
    size_t currentFileSize_ = 0;
};

// 回调日志输出（用于集成外部日志系统）
export class CallbackLogSink : public ILogSink {
public:
    using CallbackFunc = std::function<void(const LogMessage&)>;
    
    explicit CallbackLogSink(CallbackFunc callback) 
        : callback_(std::move(callback)) {}
    
    void Write(const LogMessage& message) override {
        if (callback_) {
            callback_(message);
        }
    }
    
    void Flush() override {}
    
private:
    CallbackFunc callback_;
};

// 主日志器类
export class Logger {
public:
    static Logger& GetInstance();
    
    // 初始化/清理
    void Initialize(const std::string& logFile = "", LogLevel minLevel = LogLevel::Info);
    void Shutdown();
    
    // 添加输出目标
    void AddSink(std::unique_ptr<ILogSink> sink);
    
    // 设置最小日志级别
    void SetMinLevel(LogLevel level) { minLevel_ = level; }
    LogLevel GetMinLevel() const { return minLevel_; }
    
    // 日志输出方法
    void Log(LogLevel level, const std::string& message, 
             const char* file = "", int line = 0);
    
    // 便捷方法
    void Trace(const std::string& message, const char* file = "", int line = 0) {
        Log(LogLevel::Trace, message, file, line);
    }
    
    void Debug(const std::string& message, const char* file = "", int line = 0) {
        Log(LogLevel::Debug, message, file, line);
    }
    
    void Info(const std::string& message, const char* file = "", int line = 0) {
        Log(LogLevel::Info, message, file, line);
    }
    
    void Warning(const std::string& message, const char* file = "", int line = 0) {
        Log(LogLevel::Warning, message, file, line);
    }
    
    void Error(const std::string& message, const char* file = "", int line = 0) {
        Log(LogLevel::Error, message, file, line);
    }
    
    void Fatal(const std::string& message, const char* file = "", int line = 0) {
        Log(LogLevel::Fatal, message, file, line);
    }
    
    // 格式化日志
    template<typename... Args>
    void TraceFormat(const char* file, int line, const char* format, Args... args) {
        if (minLevel_ <= LogLevel::Trace) {
            Log(LogLevel::Trace, FormatString(format, args...), file, line);
        }
    }
    
    template<typename... Args>
    void DebugFormat(const char* file, int line, const char* format, Args... args) {
        if (minLevel_ <= LogLevel::Debug) {
            Log(LogLevel::Debug, FormatString(format, args...), file, line);
        }
    }
    
    template<typename... Args>
    void InfoFormat(const char* file, int line, const char* format, Args... args) {
        if (minLevel_ <= LogLevel::Info) {
            Log(LogLevel::Info, FormatString(format, args...), file, line);
        }
    }
    
    template<typename... Args>
    void WarningFormat(const char* file, int line, const char* format, Args... args) {
        if (minLevel_ <= LogLevel::Warning) {
            Log(LogLevel::Warning, FormatString(format, args...), file, line);
        }
    }
    
    template<typename... Args>
    void ErrorFormat(const char* file, int line, const char* format, Args... args) {
        if (minLevel_ <= LogLevel::Error) {
            Log(LogLevel::Error, FormatString(format, args...), file, line);
        }
    }
    
    template<typename... Args>
    void FatalFormat(const char* file, int line, const char* format, Args... args) {
        if (minLevel_ <= LogLevel::Fatal) {
            Log(LogLevel::Fatal, FormatString(format, args...), file, line);
        }
    }
    
    // 流式日志（使用宏更方便）
    class LogStream {
    public:
        LogStream(Logger& logger, LogLevel level, const char* file, int line)
            : logger_(logger), level_(level), file_(file), line_(line) {}
        
        ~LogStream() {
            if (!message_.str().empty()) {
                logger_.Log(level_, message_.str(), file_, line_);
            }
        }
        
        template<typename T>
        LogStream& operator<<(const T& value) {
            message_ << value;
            return *this;
        }
        
    private:
        Logger& logger_;
        LogLevel level_;
        const char* file_;
        int line_;
        std::stringstream message_;
    };
    
private:
    Logger() = default;
    ~Logger();
    
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    // 格式化字符串
    template<typename... Args>
    static std::string FormatString(const char* format, Args... args) {
        char buffer[4096];
        snprintf(buffer, sizeof(buffer), format, args...);
        return std::string(buffer);
    }
    
    std::vector<std::unique_ptr<ILogSink>> sinks_;
    std::mutex mutex_;
    LogLevel minLevel_ = LogLevel::Info;
    bool initialized_ = false;
};
