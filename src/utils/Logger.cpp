// src/Core/Utils/Logger.cpp
module;


module Logger;
import Framework.Platform;

// LogMessage方法实现
std::string LogMessage::ToString(bool includeThreadId) const {
    std::stringstream ss;
    
    // 时间戳
    auto timeT = std::chrono::system_clock::to_time_t(timestamp);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        timestamp.time_since_epoch()
    ) % 1000;
    
    ss << std::put_time(std::localtime(&timeT), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    
    // 线程ID
    if (includeThreadId) {
        ss << " [" << std::this_thread::get_id() << "]";
    }
    
    // 日志级别
    static const char* levelStrings[] = {
        "TRACE", "DEBUG", "INFO", "WARNING", "ERROR", "FATAL"
    };
    
    ss << " [" << levelStrings[static_cast<int>(level)] << "] ";
    
    // 消息
    ss << message;
    
    // 源文件信息
    if (!sourceFile.empty()) {
        ss << " (" << sourceFile;
        if (sourceLine > 0) {
            ss << ":" << sourceLine;
        }
        ss << ")";
    }
    
    return ss.str();
}

// ConsoleLogSink实现
void ConsoleLogSink::Write(const LogMessage& message) {
    std::scoped_lock<std::mutex> lock(mutex_);
    
    // 为不同级别设置颜色（仅Windows控制台）
    #ifdef _WIN32
        static HANDLE consoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);
        WORD originalAttributes;
        CONSOLE_SCREEN_BUFFER_INFO consoleInfo;
        
        GetConsoleScreenBufferInfo(consoleHandle, &consoleInfo);
        originalAttributes = consoleInfo.wAttributes;
        
        switch (message.level) {
            case LogLevel::Trace:
                SetConsoleTextAttribute(consoleHandle, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
                break;
            case LogLevel::Debug:
                SetConsoleTextAttribute(consoleHandle, FOREGROUND_INTENSITY | FOREGROUND_GREEN);
                break;
            case LogLevel::Info:
                SetConsoleTextAttribute(consoleHandle, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
                break;
            case LogLevel::Warning:
                SetConsoleTextAttribute(consoleHandle, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN);
                break;
            case LogLevel::Error:
                SetConsoleTextAttribute(consoleHandle, FOREGROUND_INTENSITY | FOREGROUND_RED);
                break;
            case LogLevel::Fatal:
                SetConsoleTextAttribute(consoleHandle, BACKGROUND_RED | FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
                break;
        }
    #endif
    
    std::cout << message.ToString() << std::endl;
    
    #ifdef _WIN32
        SetConsoleTextAttribute(consoleHandle, originalAttributes);
    #endif
}

// FileLogSink实现
FileLogSink::FileLogSink(const std::string& filePath) : filePath_(filePath) {
    // 确保目录存在
    std::filesystem::path path(filePath);
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }
    
    // 使用C方法打开文件
    if (fopen_s(&fileStream_, filePath.c_str(), "a+") != 0) fileStream_ = nullptr;
    if (!fileStream_) {
        std::cerr << "Failed to open log file: " << filePath << std::endl;
    }
}

FileLogSink::~FileLogSink() {
    if (fileStream_) {
        fclose(fileStream_);
    }
}

void FileLogSink::Write(const LogMessage& message) {
    std::scoped_lock<std::mutex> lock(mutex_);
    if (fileStream_) {
        std::string logLine = message.ToString() + "\n";
        fwrite(logLine.c_str(), 1, logLine.size(), fileStream_);
    }
}

void FileLogSink::Flush() {
    if (fileStream_) {
        fflush(fileStream_);
    }
}

// RollingFileLogSink实现
RollingFileLogSink::RollingFileLogSink(const std::string& basePath, size_t maxFileSize, int maxFiles)
    : basePath_(basePath), maxFileSize_(maxFileSize), maxFiles_(maxFiles) {
    
    // 确保目录存在
    std::filesystem::path path(basePath);
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }
    
    // 打开初始文件
    RollFileIfNeeded();
}

RollingFileLogSink::~RollingFileLogSink() {
    if (fileStream_) {
        fclose(fileStream_);
    }
}

void RollingFileLogSink::Write(const LogMessage& message) {
    std::scoped_lock<std::mutex> lock(mutex_);
    
    // 检查是否需要滚动
    RollFileIfNeeded();
    
    if (fileStream_) {
        std::string logLine = message.ToString() + "\n";
        size_t written = fwrite(logLine.c_str(), 1, logLine.size(), fileStream_);
        currentFileSize_ += written;
    }
}

void RollingFileLogSink::Flush() {
    if (fileStream_) {
        fflush(fileStream_);
    }
}

void RollingFileLogSink::RollFileIfNeeded() {
    if (!fileStream_ || currentFileSize_ >= maxFileSize_) {
        if (fileStream_) {
            fclose(fileStream_);
            fileStream_ = nullptr;
        }
        
        // 删除最旧的文件
        if (maxFiles_ > 0) {
            for (int i = maxFiles_ - 1; i >= 0; --i) {
                std::string oldFile = basePath_ + "." + std::to_string(i);
                std::string newFile = basePath_ + "." + std::to_string(i + 1);
                
                if (std::filesystem::exists(oldFile)) {
                    if (i == maxFiles_ - 1) {
                        std::filesystem::remove(oldFile);
                    } else {
                        std::filesystem::rename(oldFile, newFile);
                    }
                }
            }
            
            // 重命名当前文件为.0
            std::string currentFile = GetCurrentFileName();
            if (std::filesystem::exists(currentFile)) {
                std::filesystem::rename(currentFile, basePath_ + ".0");
            }
        }
        
        // 创建新文件
        std::string newFile = GetCurrentFileName();
        if (fopen_s(&fileStream_, newFile.c_str(), "w+") != 0) fileStream_ = nullptr;
        currentFileSize_ = 0;

        if (!fileStream_) {
            std::cerr << "Failed to open log file: " << newFile << std::endl;
        }
    }
}

std::string RollingFileLogSink::GetCurrentFileName() const {
    return basePath_;
}

// Logger单例实现
Logger& Logger::GetInstance() {
    static Logger instance;
    return instance;
}

Logger::~Logger() {
    // 析构中清理可能抛 std::system_error（文件/线程操作失败）——析构抛异常会 terminate，必须吞掉
    try {
        Shutdown();
    } catch (const std::exception&) {
    }
}

void Logger::Initialize(const std::string& logFile, LogLevel minLevel) {
    //std::scoped_lock<std::mutex> lock(mutex_);
    
    if (initialized_) {
        return;
    }
    
    minLevel_ = minLevel;
    
    // 总是添加控制台输出
    AddSink(std::make_unique<ConsoleLogSink>());
    
    // 如果指定了日志文件，添加文件输出
    if (!logFile.empty()) {
        AddSink(std::make_unique<FileLogSink>(logFile));
        
        // 记录初始化信息
        Info("Logger initialized with file: " + logFile);
    } else {
        Info("Logger initialized (console only)");
    }
    
    initialized_ = true;
}

void Logger::Shutdown() {
    std::scoped_lock<std::mutex> lock(mutex_);
    
    if (!initialized_) {
        return;
    }
    
    Info("Logger shutting down");
    
    // 刷新所有输出
    for (auto& sink : sinks_) {
        sink->Flush();
    }
    
    sinks_.clear();
    initialized_ = false;
}

void Logger::AddSink(std::unique_ptr<ILogSink> sink) {
    std::scoped_lock<std::mutex> lock(mutex_);
    sinks_.push_back(std::move(sink));
}

void Logger::Log(LogLevel level, const std::string& message, 
                 const char* file, int line) {
    // 检查级别
    if (level < minLevel_) {
        return;
    }
    
    LogMessage logMsg;
    logMsg.timestamp = std::chrono::system_clock::now();
    logMsg.level = level;
    logMsg.message = message;
    logMsg.threadId = std::this_thread::get_id();
    
    if (file && file[0] != '\0') {
        logMsg.sourceFile = file;
        logMsg.sourceLine = line;
    }
    
    std::scoped_lock<std::mutex> lock(mutex_);
    for (auto& sink : sinks_) {
        sink->Write(logMsg);
    }
    
    // 如果是FATAL错误，立即刷新并抛出异常
    if (level == LogLevel::Fatal) {
        for (auto& sink : sinks_) {
            sink->Flush();
        }
        throw std::runtime_error("FATAL: " + message);
    }
}