// ResourceManager.ixx
// 资源管理系统，整合Asset和UnifiedResource的功能

module;

#include "../../pch.h"

#pragma comment(lib, "windowscodecs.lib")

export module Framework.ResourceManager;

import <string>;
import <vector>;
import <unordered_map>;
import <functional>;
import <memory>;
import <thread>;
import <mutex>;
import <condition_variable>;
import <queue>;
import <chrono>;
import <fstream>;
import <sstream>;
import <list>;
import <algorithm>;

import Utils;
import Framework.Graphics;

using namespace Microsoft::WRL;

// 资源类型枚举
export enum class ResourceType {
    // 美术资源
    Color,          // 纯色资源
    Bitmap,         // 位图资源
    Vector,         // 矢量图形
    Animation,      // 动画序列
    Font,           // 字体资源
    
    // 剧情资源  
    Dialogue,       // 对话资源
    StoryNode,      // 剧情节点
    
    // 音频资源
    Sound,          // 音效
    Music,          // 音乐
    
    // 数据资源
    Config,         // 配置文件
    Localization,   // 本地化文本
};

// 资源生命周期
export enum class ResourceLifecycle {
    Game,           // 游戏生命周期（整个游戏运行期间）
    Scene           // 场景生命周期（仅当前场景有效）
};

// 资源状态
export enum class ResourceState {
    Unloaded,       // 未加载
    Loading,        // 加载中
    Loaded,         // 已加载
    Error,          // 加载错误
    Unloading       // 卸载中
};

// 资源基类
export class Resource {
public:
    virtual ~Resource() = default;
    
    // 基本信息
    virtual ResourceType GetType() const = 0;
    virtual std::string GetName() const { return name; }
    virtual std::string GetPath() const { return path; }
    
    // 状态管理
    virtual ResourceState GetState() const { return state; }
    virtual bool IsLoaded() const { return state == ResourceState::Loaded; }
    virtual bool IsError() const { return state == ResourceState::Error; }
    
    // 生命周期
    virtual bool Load() = 0;
    virtual bool LoadFromMemory(const void* data, size_t size) = 0;
    virtual void Unload() = 0;
    virtual bool Save(const std::string& filePath = "") = 0;
    
    // 内存信息
    virtual size_t GetMemoryUsage() const { return memoryUsage; }
    virtual time_t GetLastAccessTime() const { return lastAccessTime; }
    
    // 更新访问时间
    void UpdateAccessTime() {
        lastAccessTime = std::chrono::system_clock::to_time_t(
            std::chrono::system_clock::now()
        );
    }
    
    // 依赖关系
    void AddDependency(const std::string& resourceName) {
        dependencies.push_back(resourceName);
    }
    
    const std::vector<std::string>& GetDependencies() const {
        return dependencies;
    }
    
    // 元数据
    void SetMetadata(const std::string& key, const std::string& value) {
        metadata[key] = value;
    }
    
    std::string GetMetadata(const std::string& key, const std::string& defaultValue = "") const {
        auto it = metadata.find(key);
        if (it != metadata.end()) return it->second;
        return defaultValue;
    }
    
    bool HasMetadata(const std::string& key) const {
        return metadata.find(key) != metadata.end();
    }
    
    // 生命周期管理
    ResourceLifecycle GetLifecycle() const { return lifecycle; }
    void SetLifecycle(ResourceLifecycle lifecycle) { this->lifecycle = lifecycle; }
    
protected:
    std::string name;
    std::string path;
    ResourceState state = ResourceState::Unloaded;
    ResourceLifecycle lifecycle = ResourceLifecycle::Game; // 默认游戏生命周期
    size_t memoryUsage = 0;
    time_t lastAccessTime = 0;
    
    std::vector<std::string> dependencies;
    std::unordered_map<std::string, std::string> metadata;
    
    friend class ResourceManager;
};

// 美术资源基类
export class ArtResource : public Resource {
public:
    // 渲染接口
    virtual void Render(WinRTGraphicsContext* context, 
                       const RectF& destRect, 
                       float opacity = 1.0f) = 0;
    
    virtual void Render(WinRTGraphicsContext* context,
                       const RectF& destRect,
                       const RectF& sourceRect,
                       float opacity = 1.0f) = 0;
    
    // 尺寸信息
    virtual UINT GetWidth() const { return width; }
    virtual UINT GetHeight() const { return height; }
    
protected:
    UINT width = 0;
    UINT height = 0;
};

// 颜色资源
export class ColorResource : public ArtResource {
public:
    ColorResource() = default;
    ColorResource(const ColorF& color, const std::string& name = "") {
        this->color = color;
        this->name = name.empty() ? "Color_" + color.ToHex() : name;
        state = ResourceState::Loaded;
        memoryUsage = sizeof(ColorF);
    }
    
    ResourceType GetType() const override { return ResourceType::Color; }
    
    bool Load() override {
        state = ResourceState::Loaded;
        memoryUsage = sizeof(ColorF);
        UpdateAccessTime();
        return true;
    }
    
    bool LoadFromMemory(const void* data, size_t size) override {
        if (size >= sizeof(ColorF)) {
            color = *reinterpret_cast<const ColorF*>(data);
            state = ResourceState::Loaded;
            memoryUsage = sizeof(ColorF);
            UpdateAccessTime();
            return true;
        }
        return false;
    }
    
    void Unload() override {
        state = ResourceState::Unloaded;
        memoryUsage = 0;
    }
    
    bool Save(const std::string& filePath = "") override {
        return true;
    }
    
    void Render(WinRTGraphicsContext* context, 
               const RectF& destRect, 
               float opacity = 1.0f) override {
        if (!context || state != ResourceState::Loaded) return;
        
        context->FillRectangle(destRect, color.Opacity(opacity));
    }
    
    void Render(WinRTGraphicsContext* context,
               const RectF& destRect,
               const RectF& sourceRect,
               float opacity = 1.0f) override {
        Render(context, destRect, opacity);
    }
    
    const ColorF& GetColor() const { return color; }
    void SetColor(const ColorF& newColor) {
        color = newColor;
        UpdateAccessTime();
    }
    
private:
    ColorF color;
};

// 位图资源
export class BitmapResource : public ArtResource {
public:
    BitmapResource() = default;
    ~BitmapResource() {
        Unload();
    }
    
    ResourceType GetType() const override { return ResourceType::Bitmap; }
    
    bool Load() override {
        if (path.empty()) return false;
        
        std::wstring wpath(path.begin(), path.end());
        return LoadFromFile(wpath);
    }
    
    bool LoadFromMemory(const void* data, size_t size) override {
        Unload();
        
        // 使用WIC从内存加载
        ComPtr<IWICImagingFactory> wicFactory;
        HRESULT hr = CoCreateInstance(
            CLSID_WICImagingFactory,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&wicFactory)
        );
        
        if (FAILED(hr)) return false;
        
        // 创建内存流
        ComPtr<IWICStream> stream;
        hr = wicFactory->CreateStream(&stream);
        if (FAILED(hr)) return false;
        
        hr = stream->InitializeFromMemory(
            const_cast<BYTE*>(static_cast<const BYTE*>(data)),
            static_cast<DWORD>(size)
        );
        
        if (FAILED(hr)) return false;
        
        return LoadFromWICStream(wicFactory.Get(), stream.Get());
    }
    
    void Unload() override {
        bitmap.Reset();
        state = ResourceState::Unloaded;
        memoryUsage = 0;
        width = 0;
        height = 0;
    }
    
    bool Save(const std::string& filePath = "") override {
        if (!bitmap || state != ResourceState::Loaded) return false;
        
        // 简化实现
        return false;
    }
    
    void Render(WinRTGraphicsContext* context, 
               const RectF& destRect, 
               float opacity = 1.0f) override {
        if (!context || !bitmap || state != ResourceState::Loaded) return;
        
        context->DrawBitmap(
            bitmap.Get(),
            destRect,
            opacity
        );
    }
    
    void Render(WinRTGraphicsContext* context,
               const RectF& destRect,
               const RectF& sourceRect,
               float opacity = 1.0f) override {
        if (!context || !bitmap || state != ResourceState::Loaded) return;
        
        context->DrawBitmap(
            bitmap.Get(),
            destRect,
            sourceRect,
            opacity
        );
    }
    
    ID2D1Bitmap* GetBitmap() const { return bitmap.Get(); }
    
    void SetD2DContext(ID2D1DeviceContext* context) {
        d2dContext = context;
    }
    
private:
    bool LoadFromFile(const std::wstring& filePath) {
        Unload();
        
        // 使用WIC加载图像
        ComPtr<IWICImagingFactory> wicFactory;
        HRESULT hr = CoCreateInstance(
            CLSID_WICImagingFactory,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&wicFactory)
        );
        
        if (FAILED(hr)) return false;
        
        // 创建解码器
        ComPtr<IWICBitmapDecoder> decoder;
        hr = wicFactory->CreateDecoderFromFilename(
            filePath.c_str(),
            nullptr,
            GENERIC_READ,
            WICDecodeMetadataCacheOnLoad,
            &decoder
        );
        
        if (FAILED(hr)) return false;
        
        // 获取第一帧
        ComPtr<IWICBitmapFrameDecode> frame;
        hr = decoder->GetFrame(0, &frame);
        if (FAILED(hr)) return false;
        
        return LoadFromWICFrame(wicFactory.Get(), frame.Get());
    }
    
    bool LoadFromWICStream(IWICImagingFactory* wicFactory, IWICStream* stream) {
        // 创建解码器
        ComPtr<IWICBitmapDecoder> decoder;
        HRESULT hr = wicFactory->CreateDecoderFromStream(
            stream,
            nullptr,
            WICDecodeMetadataCacheOnLoad,
            &decoder
        );
        
        if (FAILED(hr)) return false;
        
        // 获取第一帧
        ComPtr<IWICBitmapFrameDecode> frame;
        hr = decoder->GetFrame(0, &frame);
        if (FAILED(hr)) return false;
        
        return LoadFromWICFrame(wicFactory, frame.Get());
    }
    
    bool LoadFromWICFrame(IWICImagingFactory* wicFactory, IWICBitmapFrameDecode* frame) {
        if (!wicFactory || !frame || !d2dContext) return false;
        
        // 转换格式为BGRA
        ComPtr<IWICFormatConverter> converter;
        HRESULT hr = wicFactory->CreateFormatConverter(&converter);
        if (FAILED(hr)) return false;
        
        hr = converter->Initialize(
            frame,
            GUID_WICPixelFormat32bppPBGRA,
            WICBitmapDitherTypeNone,
            nullptr,
            0.0f,
            WICBitmapPaletteTypeMedianCut
        );
        
        if (FAILED(hr)) return false;
        
        // 获取尺寸
        UINT w, h;
        hr = converter->GetSize(&w, &h);
        if (FAILED(hr)) return false;
        
        width = w;
        height = h;
        
        // 创建位图
        hr = d2dContext->CreateBitmapFromWicBitmap(
            converter.Get(),
            nullptr,
            &bitmap
        );
        
        if (SUCCEEDED(hr)) {
            state = ResourceState::Loaded;
            memoryUsage = width * height * 4; // 32bpp
            UpdateAccessTime();
            return true;
        }
        
        state = ResourceState::Error;
        return false;
    }
    
    ComPtr<ID2D1Bitmap> bitmap;
    ID2D1DeviceContext* d2dContext = nullptr;
};

// 动画资源抽象基类
export class AnimationResource : public ArtResource {
public:
    virtual void Update(float deltaTime) = 0;
};

// 音频资源基类
export class AudioResource : public Resource {
public:
    virtual bool Play() = 0;
    virtual bool Pause() = 0;
    virtual bool Stop() = 0;
    virtual bool IsPlaying() const = 0;
    
    virtual bool SetVolume(float volume) = 0;
    virtual float GetVolume() const = 0;
    
    virtual bool SetLooping(bool looping) = 0;
    virtual bool IsLooping() const = 0;
};

// 音乐资源
export class MusicResource : public AudioResource {
public:
    ResourceType GetType() const override { return ResourceType::Music; }
    
    bool Load() override {
        if (path.empty()) {
            state = ResourceState::Error;
            return false;
        }
        
        // 这里可以添加加载音乐文件的代码
        state = ResourceState::Loaded;
        memoryUsage = 0; // 实际内存使用需要根据音频文件大小计算
        UpdateAccessTime();
        return true;
    }
    
    bool LoadFromMemory(const void* data, size_t size) override {
        // 这里可以添加从内存加载音乐的代码
        state = ResourceState::Loaded;
        memoryUsage = size;
        UpdateAccessTime();
        return true;
    }
    
    void Unload() override {
        state = ResourceState::Unloaded;
        memoryUsage = 0;
    }
    
    bool Save(const std::string& filePath = "") override {
        // 简化实现
        return false;
    }
    
    bool Play() override {
        // 这里可以添加播放音乐的代码
        return true;
    }
    
    bool Pause() override {
        // 这里可以添加暂停音乐的代码
        return true;
    }
    
    bool Stop() override {
        // 这里可以添加停止音乐的代码
        return true;
    }
    
    bool IsPlaying() const override {
        // 这里可以添加检查音乐是否正在播放的代码
        return false;
    }
    
    bool SetVolume(float volume) override {
        this->volume = std::max(0.0f, std::min(1.0f, volume));
        return true;
    }
    
    float GetVolume() const override {
        return volume;
    }
    
    bool SetLooping(bool looping) override {
        this->looping = looping;
        return true;
    }
    
    bool IsLooping() const override {
        return looping;
    }
    
    bool FadeIn(float duration) {
        // 这里可以添加淡入效果的代码
        return true;
    }
    
    bool FadeOut(float duration) {
        // 这里可以添加淡出效果的代码
        return true;
    }
    
private:
    float volume = 1.0f;
    bool looping = false;
};

// 音效资源
export class SoundEffectResource : public AudioResource {
public:
    ResourceType GetType() const override { return ResourceType::Sound; }
    
    bool Load() override {
        if (path.empty()) {
            state = ResourceState::Error;
            return false;
        }
        
        // 这里可以添加加载音效文件的代码
        state = ResourceState::Loaded;
        memoryUsage = 0; // 实际内存使用需要根据音频文件大小计算
        UpdateAccessTime();
        return true;
    }
    
    bool LoadFromMemory(const void* data, size_t size) override {
        // 这里可以添加从内存加载音效的代码
        state = ResourceState::Loaded;
        memoryUsage = size;
        UpdateAccessTime();
        return true;
    }
    
    void Unload() override {
        state = ResourceState::Unloaded;
        memoryUsage = 0;
    }
    
    bool Save(const std::string& filePath = "") override {
        // 简化实现
        return false;
    }
    
    bool Play() override {
        // 这里可以添加播放音效的代码
        return true;
    }
    
    bool Pause() override {
        // 这里可以添加暂停音效的代码
        return true;
    }
    
    bool Stop() override {
        // 这里可以添加停止音效的代码
        return true;
    }
    
    bool IsPlaying() const override {
        // 这里可以添加检查音效是否正在播放的代码
        return false;
    }
    
    bool SetVolume(float volume) override {
        this->volume = std::max(0.0f, std::min(1.0f, volume));
        return true;
    }
    
    float GetVolume() const override {
        return volume;
    }
    
    bool SetLooping(bool looping) override {
        this->looping = looping;
        return true;
    }
    
    bool IsLooping() const override {
        return looping;
    }
    
    bool PlayOneShot() {
        // 这里可以添加播放一次性音效的代码
        return true;
    }
    
private:
    float volume = 1.0f;
    bool looping = false;
};

// 对话资源
export class DialogueResource : public Resource {
public:
    struct DialogueEntry {
        std::string id;
        std::string characterId;
        std::string characterName;
        std::string text;
        std::string emotion;
        std::string background;
        std::string soundEffect;
        float duration = 0.0f; // 自动播放时长，0表示手动
        
        // 选项
        struct Choice {
            std::string text;
            std::string nextDialogueId;
            std::string condition; // 触发条件
            std::string effect;    // 选择效果
        };
        
        std::vector<Choice> choices;
        
        // 解析逗号分隔的行
        static DialogueEntry ParseFromCSV(const std::string& csvLine) {
            DialogueEntry entry;
            std::vector<std::string> fields;
            
            std::string currentField;
            bool inQuotes = false;
            
            for (char c : csvLine) {
                if (c == '"') {
                    inQuotes = !inQuotes;
                } else if (c == ',' && !inQuotes) {
                    fields.push_back(Trim(currentField));
                    currentField.clear();
                } else {
                    currentField += c;
                }
            }
            fields.push_back(Trim(currentField));
            
            // 解析字段
            if (fields.size() >= 1) entry.id = fields[0];
            if (fields.size() >= 2) entry.characterId = fields[1];
            if (fields.size() >= 3) entry.characterName = fields[2];
            if (fields.size() >= 4) entry.text = fields[3];
            if (fields.size() >= 5) entry.emotion = fields[4];
            if (fields.size() >= 6) entry.background = fields[5];
            if (fields.size() >= 7) entry.soundEffect = fields[6];
            if (fields.size() >= 8 && !fields[7].empty()) {
                entry.duration = std::stof(fields[7]);
            }
            
            // 解析选项（如果有）
            if (fields.size() >= 9) {
                entry.choices = ParseChoices(fields[8]);
            }
            
            return entry;
        }
        
        static std::vector<Choice> ParseChoices(const std::string& choicesStr) {
            std::vector<Choice> choices;
            
            // 格式：选项1文本->下一对话ID:条件:效果|选项2文本->...
            std::stringstream ss(choicesStr);
            std::string choiceStr;
            
            while (std::getline(ss, choiceStr, '|')) {
                if (choiceStr.empty()) continue;
                
                Choice choice;
                size_t arrowPos = choiceStr.find("->");
                if (arrowPos != std::string::npos) {
                    choice.text = choiceStr.substr(0, arrowPos);
                    
                    std::string rest = choiceStr.substr(arrowPos + 2);
                    size_t colonPos1 = rest.find(':');
                    
                    if (colonPos1 != std::string::npos) {
                        choice.nextDialogueId = rest.substr(0, colonPos1);
                        
                        size_t colonPos2 = rest.find(':', colonPos1 + 1);
                        if (colonPos2 != std::string::npos) {
                            choice.condition = rest.substr(colonPos1 + 1, colonPos2 - colonPos1 - 1);
                            choice.effect = rest.substr(colonPos2 + 1);
                        } else {
                            choice.condition = rest.substr(colonPos1 + 1);
                        }
                    } else {
                        choice.nextDialogueId = rest;
                    }
                } else {
                    choice.text = choiceStr;
                }
                
                choices.push_back(choice);
            }
            
            return choices;
        }
        
        static std::string Trim(const std::string& str) {
            size_t first = str.find_first_not_of(" \t\n\r\"");
            if (first == std::string::npos) return "";
            size_t last = str.find_last_not_of(" \t\n\r\"");
            return str.substr(first, last - first + 1);
        }
    };
    
    DialogueResource() = default;
    
    ResourceType GetType() const override { return ResourceType::Dialogue; }
    
    bool Load() override {
        if (path.empty()) return false;
        
        std::ifstream file(path);
        if (!file.is_open()) {
            state = ResourceState::Error;
            return false;
        }
        
        dialogues.clear();
        std::string line;
        int lineNumber = 0;
        
        // 跳过UTF-8 BOM（如果有）
        char bom[3];
        file.read(bom, 3);
        if (!(bom[0] == (char)0xEF && bom[1] == (char)0xBB && bom[2] == (char)0xBF)) {
            file.seekg(0); // 没有BOM，重置到文件开头
        } else {
            lineNumber = 1;
        }
        
        while (std::getline(file, line)) {
            lineNumber++;
            
            // 跳过空行和注释
            if (line.empty() || line[0] == '#') continue;
            
            try {
                DialogueEntry entry = DialogueEntry::ParseFromCSV(line);
                if (!entry.id.empty()) {
                    dialogues[entry.id] = entry;
                }
            } catch (const std::exception& e) {
                // 记录解析错误
                SetMetadata("parse_error_line_" + std::to_string(lineNumber), e.what());
            }
        }
        
        file.close();
        
        state = dialogues.empty() ? ResourceState::Error : ResourceState::Loaded;
        memoryUsage = CalculateMemoryUsage();
        UpdateAccessTime();
        
        return state == ResourceState::Loaded;
    }
    
    bool LoadFromMemory(const void* data, size_t size) override {
        if (!data || size == 0) return false;
        
        std::string content(static_cast<const char*>(data), size);
        std::stringstream ss(content);
        
        dialogues.clear();
        std::string line;
        int lineNumber = 0;
        
        while (std::getline(ss, line)) {
            lineNumber++;
            
            // 跳过空行和注释
            if (line.empty() || line[0] == '#') continue;
            
            try {
                DialogueEntry entry = DialogueEntry::ParseFromCSV(line);
                if (!entry.id.empty()) {
                    dialogues[entry.id] = entry;
                }
            } catch (const std::exception& e) {
                SetMetadata("parse_error_line_" + std::to_string(lineNumber), e.what());
            }
        }
        
        state = dialogues.empty() ? ResourceState::Error : ResourceState::Loaded;
        memoryUsage = CalculateMemoryUsage();
        UpdateAccessTime();
        
        return state == ResourceState::Loaded;
    }
    
    void Unload() override {
        dialogues.clear();
        state = ResourceState::Unloaded;
        memoryUsage = 0;
    }
    
    bool Save(const std::string& filePath = "") override {
        if (state != ResourceState::Loaded) return false;
        
        std::string savePath = filePath.empty() ? path : filePath;
        std::ofstream file(savePath);
        if (!file.is_open()) return false;
        
        // 写入对话数据
        for (const auto& [id, entry] : dialogues) {
            file << id << "," 
                 << entry.characterId << "," 
                 << entry.characterName << "," 
                 << entry.text << "," 
                 << entry.emotion << "," 
                 << entry.background << "," 
                 << entry.soundEffect << "," 
                 << entry.duration;
            
            // 写入选项
            if (!entry.choices.empty()) {
                file << ",";
                for (size_t i = 0; i < entry.choices.size(); i++) {
                    const auto& choice = entry.choices[i];
                    file << choice.text << "->" << choice.nextDialogueId;
                    if (!choice.condition.empty()) {
                        file << ":" << choice.condition;
                        if (!choice.effect.empty()) {
                            file << ":" << choice.effect;
                        }
                    }
                    if (i < entry.choices.size() - 1) {
                        file << "|";
                    }
                }
            }
            file << "\n";
        }
        
        file.close();
        return true;
    }
    
    const std::unordered_map<std::string, DialogueEntry>& GetDialogues() const {
        return dialogues;
    }
    
    const DialogueEntry* GetDialogue(const std::string& id) const {
        auto it = dialogues.find(id);
        return it != dialogues.end() ? &(it->second) : nullptr;
    }
    
private:
    size_t CalculateMemoryUsage() const {
        size_t size = 0;
        for (const auto& [id, entry] : dialogues) {
            size += id.size() + entry.characterId.size() + entry.characterName.size() + 
                    entry.text.size() + entry.emotion.size() + entry.background.size() + 
                    entry.soundEffect.size();
            for (const auto& choice : entry.choices) {
                size += choice.text.size() + choice.nextDialogueId.size() + 
                        choice.condition.size() + choice.effect.size();
            }
        }
        return size;
    }
    
    std::unordered_map<std::string, DialogueEntry> dialogues;
};

// 资源管理器前向声明
export class ResourceManager;

// 资源加载任务
export class ResourceLoader {
public:
    static ResourceLoader& GetInstance() {
        static ResourceLoader instance;
        return instance;
    }
    
    struct LoadTask {
        std::string path;
        ResourceType type;
        std::string resourceName;
        ResourceLifecycle lifecycle;
        std::function<void(std::shared_ptr<Resource>)> callback;
    };
    
    void Initialize(WinRTGraphicsContext* context = nullptr) {
        if (context) {
            this->d2dContext = context->GetD2DContext();
        }
        
        // 启动加载线程
        loadThread = std::thread(&ResourceLoader::LoadThreadFunc, this);
    }
    
    void Shutdown() {
        {
            std::scoped_lock<std::mutex> lock(queueMutex);
            shutdown = true;
        }
        condition.notify_all();
        
        if (loadThread.joinable()) {
            loadThread.join();
        }
    }
    
    void QueueLoad(const LoadTask& task) {
        {
            std::scoped_lock<std::mutex> lock(queueMutex);
            loadQueue.push(task);
        }
        condition.notify_one();
    }
    
    void QueueLoad(const std::string& path,
                  ResourceType type,
                  const std::string& resourceName,
                  ResourceLifecycle lifecycle = ResourceLifecycle::Game,
                  std::function<void(std::shared_ptr<Resource>)> callback = nullptr) {
        LoadTask task{path, type, resourceName, lifecycle, callback};
        QueueLoad(task);
    }
    
    std::shared_ptr<Resource> LoadImmediate(const std::string& path,
                                          ResourceType type,
                                          const std::string& resourceName,
                                          ResourceLifecycle lifecycle = ResourceLifecycle::Game);
    
    void PreloadCommonResources();
    
    bool IsLoading() const {
        std::scoped_lock<std::mutex> lock(queueMutex);
        return !loadQueue.empty();
    }
    
    size_t GetQueueSize() const {
        std::scoped_lock<std::mutex> lock(queueMutex);
        return loadQueue.size();
    }
    
private:
    ResourceLoader() = default;
    ~ResourceLoader() {
        Shutdown();
    }
    
    void LoadThreadFunc();
    
    std::thread loadThread;
    std::queue<LoadTask> loadQueue;
    mutable std::mutex queueMutex;
    std::condition_variable condition;
    bool shutdown = false;
    ID2D1DeviceContext* d2dContext = nullptr;
};

// 资源管理器
export class ResourceManager {
public:
    static ResourceManager& GetInstance() {
        static ResourceManager instance;
        return instance;
    }
    
    void Initialize(WinRTGraphicsContext* context = nullptr) {
        this->context = context;
        if (context) {
            this->d2dContext = context->GetD2DContext();
        }
        
        // 初始化资源池
        InitializeResourcePools();
    }
    
    // 设置缓存大小限制（字节）
    void SetCacheSizeLimit(size_t limit) {
        cacheSizeLimit = limit;
    }
    
    // 获取当前缓存大小限制
    size_t GetCacheSizeLimit() const {
        return cacheSizeLimit;
    }
    
    // 加载资源
    std::shared_ptr<Resource> LoadResource(const std::string& path,
                                         ResourceType type,
                                         const std::string& resourceName,
                                         ResourceLifecycle lifecycle = ResourceLifecycle::Game) {
        // 检查资源是否已存在
        if (auto existing = GetResource(resourceName)) {
            return existing;
        }
        
        // 尝试从资源池获取
        auto resource = GetFromResourcePool(type, resourceName);
        if (!resource) {
            // 创建并加载资源
            resource = CreateResource(type);
            if (!resource) return nullptr;
        }
        
        resource->name = resourceName;
        resource->path = path;
        resource->SetLifecycle(lifecycle);
        
        // 设置D2D上下文（如果是美术资源）
        if (auto artResource = std::dynamic_pointer_cast<BitmapResource>(resource)) {
            artResource->SetD2DContext(d2dContext);
        }
        
        // 加载资源
        resource->state = ResourceState::Loading;
        if (resource->Load()) {
            AddToCache(resourceName, resource);
            return resource;
        } else {
            return nullptr;
        }
    }
    
    // 从内存加载资源
    std::shared_ptr<Resource> LoadResourceFromMemory(const void* data,
                                                   size_t size,
                                                   ResourceType type,
                                                   const std::string& resourceName,
                                                   ResourceLifecycle lifecycle = ResourceLifecycle::Game) {
        // 检查资源是否已存在
        if (auto existing = GetResource(resourceName)) {
            return existing;
        }
        
        // 尝试从资源池获取
        auto resource = GetFromResourcePool(type, resourceName);
        if (!resource) {
            // 创建并加载资源
            resource = CreateResource(type);
            if (!resource) return nullptr;
        }
        
        resource->name = resourceName;
        resource->SetLifecycle(lifecycle);
        
        // 设置D2D上下文（如果是美术资源）
        if (auto artResource = std::dynamic_pointer_cast<BitmapResource>(resource)) {
            artResource->SetD2DContext(d2dContext);
        }
        
        // 加载资源
        resource->state = ResourceState::Loading;
        if (resource->LoadFromMemory(data, size)) {
            AddToCache(resourceName, resource);
            return resource;
        } else {
            return nullptr;
        }
    }
    
    // 创建颜色资源
    std::shared_ptr<ColorResource> CreateColorResource(const ColorF& color,
                                                     const std::string& resourceName,
                                                     ResourceLifecycle lifecycle = ResourceLifecycle::Game) {
        // 检查资源是否已存在
        if (auto existing = GetResource(resourceName)) {
            if (auto colorResource = std::dynamic_pointer_cast<ColorResource>(existing)) {
                return colorResource;
            }
        }
        
        // 创建新资源
        auto resource = std::make_shared<ColorResource>(color, resourceName);
        resource->SetLifecycle(lifecycle);
        AddToCache(resourceName, resource);
        return resource;
    }
    
    // 清理场景生命周期的资源
    void CleanupSceneResources() {
        std::vector<std::string> toRemove;
        
        for (const auto& [name, resource] : resources) {
            if (resource->GetLifecycle() == ResourceLifecycle::Scene) {
                toRemove.push_back(name);
            }
        }
        
        for (const auto& name : toRemove) {
            RemoveResource(name);
        }
    }
    
    // 获取资源
    std::shared_ptr<Resource> GetResource(const std::string& resourceName) {
        auto it = resources.find(resourceName);
        if (it != resources.end()) {
            // 更新LRU列表
            UpdateLRUList(resourceName);
            it->second->UpdateAccessTime();
            return it->second;
        }
        return nullptr;
    }
    
    // 获取特定类型的资源
    template<typename T>
    std::shared_ptr<T> GetResourceAs(const std::string& resourceName) {
        return std::dynamic_pointer_cast<T>(GetResource(resourceName));
    }
    
    // 删除资源
    void RemoveResource(const std::string& resourceName) {
        auto it = resources.find(resourceName);
        if (it != resources.end()) {
            // 从LRU列表中移除
            auto lruIt = std::find(lruList.begin(), lruList.end(), resourceName);
            if (lruIt != lruList.end()) {
                lruList.erase(lruIt);
            }
            
            // 尝试将资源放回池中
            ReturnToResourcePool(it->second);
            
            resources.erase(it);
            UpdateTotalMemoryUsage();
        }
    }
    
    // 清理未使用的资源
    void CleanupUnusedResources(time_t maxUnusedTime = 300) { // 默认5分钟
        time_t currentTime = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        
        std::vector<std::string> toRemove;
        
        for (const auto& [name, resource] : resources) {
            if (resource->GetState() == ResourceState::Loaded) {
                time_t lastAccess = resource->GetLastAccessTime();
                if (currentTime - lastAccess > maxUnusedTime) {
                    toRemove.push_back(name);
                }
            }
        }
        
        for (const auto& name : toRemove) {
            RemoveResource(name);
        }
        
        // 应用缓存大小限制
        EnforceCacheSizeLimit();
    }
    
    // 预加载资源
    void PreloadResource(const std::string& path,
                        ResourceType type,
                        const std::string& resourceName,
                        ResourceLifecycle lifecycle = ResourceLifecycle::Game) {
        // 异步预加载
        ResourceLoader::GetInstance().QueueLoad(path, type, resourceName, lifecycle);
    }
    
    // 预加载多个资源
    void PreloadResources(const std::vector<std::tuple<std::string, ResourceType, std::string, ResourceLifecycle>>& resourcesToPreload) {
        for (const auto& [path, type, name, lifecycle] : resourcesToPreload) {
            PreloadResource(path, type, name, lifecycle);
        }
    }
    
    // 预加载多个资源（兼容旧接口）
    void PreloadResources(const std::vector<std::tuple<std::string, ResourceType, std::string>>& resourcesToPreload) {
        for (const auto& [path, type, name] : resourcesToPreload) {
            PreloadResource(path, type, name, ResourceLifecycle::Game);
        }
    }
    
    // 获取所有资源名称
    std::vector<std::string> GetAllResourceNames() const {
        std::vector<std::string> names;
        for (const auto& [name, resource] : resources) {
            names.push_back(name);
        }
        return names;
    }
    
    // 获取特定类型的所有资源
    std::vector<std::shared_ptr<Resource>> GetResourcesByType(ResourceType type) const {
        std::vector<std::shared_ptr<Resource>> result;
        for (const auto& [name, resource] : resources) {
            if (resource->GetType() == type) {
                result.push_back(resource);
            }
        }
        return result;
    }
    
    // 设置D2D上下文
    void SetD2DContext(ID2D1DeviceContext* context) {
        this->d2dContext = context;
    }
    
    // 获取总内存使用
    size_t GetTotalMemoryUsage() const {
        return totalMemoryUsage;
    }
    
private:
    ResourceManager() = default;
    
    // 初始化资源池
    void InitializeResourcePools() {
        // 为常用资源类型创建池
        // 例如：小尺寸的位图资源、常用颜色等
    }
    
    // 从资源池获取资源
    std::shared_ptr<Resource> GetFromResourcePool(ResourceType type, const std::string& name) {
        // 检查资源池
        auto poolIt = resourcePools.find(type);
        if (poolIt != resourcePools.end() && !poolIt->second.empty()) {
            auto resource = poolIt->second.back();
            poolIt->second.pop_back();
            return resource;
        }
        return nullptr;
    }
    
    // 将资源返回池中
    void ReturnToResourcePool(std::shared_ptr<Resource> resource) {
        if (!resource) return;
        
        // 只回收特定类型的资源
        ResourceType type = resource->GetType();
        if (type == ResourceType::Bitmap || type == ResourceType::Color) {
            // 重置资源状态
            resource->Unload();
            
            // 添加到资源池
            resourcePools[type].push_back(resource);
        }
    }
    
    // 添加到缓存
    void AddToCache(const std::string& name, std::shared_ptr<Resource> resource) {
        resources[name] = resource;
        
        // 添加到LRU列表
        lruList.push_front(name);
        
        // 更新总内存使用
        UpdateTotalMemoryUsage();
        
        // 应用缓存大小限制
        EnforceCacheSizeLimit();
    }
    
    // 更新LRU列表
    void UpdateLRUList(const std::string& name) {
        // 从当前位置移除
        auto it = std::find(lruList.begin(), lruList.end(), name);
        if (it != lruList.end()) {
            lruList.erase(it);
        }
        
        // 添加到列表开头
        lruList.push_front(name);
    }
    
    // 应用缓存大小限制
    void EnforceCacheSizeLimit() {
        if (cacheSizeLimit == 0) return;
        
        while (totalMemoryUsage > cacheSizeLimit && !lruList.empty()) {
            // 移除最久未使用的资源
            const std::string& leastUsed = lruList.back();
            RemoveResource(leastUsed);
        }
    }
    
    // 更新总内存使用
    void UpdateTotalMemoryUsage() {
        totalMemoryUsage = 0;
        for (const auto& [name, resource] : resources) {
            totalMemoryUsage += resource->GetMemoryUsage();
        }
    }
    
    // 创建资源实例
    std::shared_ptr<Resource> CreateResource(ResourceType type) {
        switch (type) {
        case ResourceType::Color:
            return std::make_shared<ColorResource>();
        case ResourceType::Bitmap:
            return std::make_shared<BitmapResource>();
        case ResourceType::Dialogue:
            return std::make_shared<DialogueResource>();
        case ResourceType::Sound:
            return std::make_shared<SoundEffectResource>();
        case ResourceType::Music:
            return std::make_shared<MusicResource>();
        default:
            return nullptr;
        }
    }
    
    std::unordered_map<std::string, std::shared_ptr<Resource>> resources;
    std::list<std::string> lruList; // LRU缓存列表
    std::unordered_map<ResourceType, std::vector<std::shared_ptr<Resource>>> resourcePools; // 资源池
    size_t cacheSizeLimit = 512 * 1024 * 1024; // 默认512MB缓存限制
    size_t totalMemoryUsage = 0;
    WinRTGraphicsContext* context = nullptr;
    ID2D1DeviceContext* d2dContext = nullptr;
};

// ResourceLoader方法实现
inline std::shared_ptr<Resource> ResourceLoader::LoadImmediate(const std::string& path,
                                                              ResourceType type,
                                                              const std::string& resourceName,
                                                              ResourceLifecycle lifecycle) {
    auto& manager = ResourceManager::GetInstance();
    return manager.LoadResource(path, type, resourceName, lifecycle);
}

inline void ResourceLoader::PreloadCommonResources() {
    // 预加载常用颜色
    auto& manager = ResourceManager::GetInstance();
    
    // 创建基本颜色资源
    manager.CreateColorResource(ColorF::FromRGB(255, 0, 0), "Red");
    manager.CreateColorResource(ColorF::FromRGB(0, 255, 0), "Green");
    manager.CreateColorResource(ColorF::FromRGB(0, 0, 255), "Blue");
    manager.CreateColorResource(ColorF::FromRGB(255, 255, 255), "White");
    manager.CreateColorResource(ColorF::FromRGB(0, 0, 0), "Black");
    manager.CreateColorResource(ColorF::FromRGB(255, 255, 0), "Yellow");
}

inline void ResourceLoader::LoadThreadFunc() {
    while (true) {
        LoadTask task;
        
        {
            std::unique_lock<std::mutex> lock(queueMutex);
            condition.wait(lock, [this]() {
                return !loadQueue.empty() || shutdown;
            });
            
            if (shutdown && loadQueue.empty()) {
                break;
            }
            
            task = loadQueue.front();
            loadQueue.pop();
        }
        
        // 执行加载
        auto& manager = ResourceManager::GetInstance();
        auto resource = manager.LoadResource(task.path, task.type, task.resourceName, task.lifecycle);
        
        // 调用回调
        if (task.callback) {
            task.callback(resource);
        }
    }
}

// 资源管理命名空间，提供便捷函数
export namespace Resources {
    // 加载资源
    inline std::shared_ptr<Resource> Load(const std::string& path,
                                         ResourceType type,
                                         const std::string& resourceName) {
        return ResourceManager::GetInstance().LoadResource(path, type, resourceName);
    }
    
    // 获取资源
    inline std::shared_ptr<Resource> Get(const std::string& resourceName) {
        return ResourceManager::GetInstance().GetResource(resourceName);
    }
    
    // 获取特定类型的资源
    template<typename T>
    inline std::shared_ptr<T> GetAs(const std::string& resourceName) {
        return ResourceManager::GetInstance().GetResourceAs<T>(resourceName);
    }
    
    // 创建颜色资源
    inline std::shared_ptr<ColorResource> CreateColor(const ColorF& color,
                                                     const std::string& resourceName) {
        return ResourceManager::GetInstance().CreateColorResource(color, resourceName);
    }
    
    // 预加载常用资源
    inline void PreloadCommon() {
        ResourceLoader::GetInstance().PreloadCommonResources();
    }
    
    // 清理未使用的资源
    inline void CleanupUnused(time_t maxUnusedTime = 300) {
        ResourceManager::GetInstance().CleanupUnusedResources(maxUnusedTime);
    }
}
