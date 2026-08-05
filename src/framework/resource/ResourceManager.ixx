// ResourceManager.ixx
// 资源管理系统，整合Asset和UnifiedResource的功能

module;


#pragma comment(lib, "windowscodecs.lib")

export module Framework.ResourceManager;
import Framework.Platform;

import std;

import Utils;
import Framework.Graphics;

using namespace Microsoft::WRL;

// 资源类型枚举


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
    virtual std::time_t GetLastAccessTime() const { return lastAccessTime; }
    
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
    std::time_t lastAccessTime = 0;
    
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
            CLSID_WICImagingFactory2,
            nullptr,
            CLSCTX_INPROC_SERVER,
            __uuidof(IWICImagingFactory), &wicFactory
        );
        
        if (Failed(hr)) return false;
        
        // 创建内存流
        ComPtr<IWICStream> stream;
        hr = wicFactory->CreateStream(&stream);
        if (Failed(hr)) return false;
        
        hr = stream->InitializeFromMemory(
            const_cast<BYTE*>(static_cast<const BYTE*>(data)),
            static_cast<DWORD>(size)
        );
        
        if (Failed(hr)) return false;
        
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
            CLSID_WICImagingFactory2,
            nullptr,
            CLSCTX_INPROC_SERVER,
            __uuidof(IWICImagingFactory), &wicFactory
        );
        
        if (Failed(hr)) return false;
        
        // 创建解码器
        ComPtr<IWICBitmapDecoder> decoder;
        hr = wicFactory->CreateDecoderFromFilename(
            filePath.c_str(),
            nullptr,
            GENERIC_READ,
            WICDecodeMetadataCacheOnLoad,
            &decoder
        );
        
        if (Failed(hr)) return false;
        
        // 获取第一帧
        ComPtr<IWICBitmapFrameDecode> frame;
        hr = decoder->GetFrame(0, &frame);
        if (Failed(hr)) return false;
        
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
        
        if (Failed(hr)) return false;
        
        // 获取第一帧
        ComPtr<IWICBitmapFrameDecode> frame;
        hr = decoder->GetFrame(0, &frame);
        if (Failed(hr)) return false;
        
        return LoadFromWICFrame(wicFactory, frame.Get());
    }
    
    bool LoadFromWICFrame(IWICImagingFactory* wicFactory, IWICBitmapFrameDecode* frame) {
        if (!wicFactory || !frame || !d2dContext) return false;
        
        // 转换格式为BGRA
        ComPtr<IWICFormatConverter> converter;
        HRESULT hr = wicFactory->CreateFormatConverter(&converter);
        if (Failed(hr)) return false;
        
        hr = converter->Initialize(
            frame,
            GUID_WICPixelFormat32bppPBGRA,
            WICBitmapDitherTypeNone,
            nullptr,
            0.0f,
            WICBitmapPaletteTypeMedianCut
        );
        
        if (Failed(hr)) return false;
        
        // 获取尺寸
        UINT w, h;
        hr = converter->GetSize(&w, &h);
        if (Failed(hr)) return false;
        
        width = w;
        height = h;
        
        // 创建位图
        hr = d2dContext->CreateBitmapFromWicBitmap(
            converter.Get(),
            nullptr,
            &bitmap
        );
        
        if (Succeeded(hr)) {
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
        std::function<std::shared_ptr<Resource>()> factory;  // 提交时类型已确定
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
    
        template<typename T>
    void QueueLoad(const std::string& path,
                   const std::string& resourceName,
                   ResourceLifecycle lifecycle = ResourceLifecycle::Game,
                   std::function<void(std::shared_ptr<Resource>)> callback = nullptr) {
        // 工厂闭包走完整加载流程（LoadResource 设置名称/生命周期/加载/入缓存）
        LoadTask task{path, [] { return std::make_shared<T>(); }, resourceName, lifecycle, callback};
        QueueLoad(task);
    }

    template<typename T>
    std::shared_ptr<T> LoadImmediate(const std::string& path,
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
        // 析构中 join 可能抛 std::system_error（线程状态异常）——析构抛异常会 terminate，必须吞掉
        try {
            Shutdown();
        } catch (const std::exception& e) {
            // 退出清理失败不阻断进程结束
        }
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
        template<typename T>
    std::shared_ptr<T> LoadResource(const std::string& path,
                                    const std::string& resourceName,
                                    ResourceLifecycle lifecycle = ResourceLifecycle::Game) {
        // 检查资源是否已存在
        if (auto existing = GetResourceAs<T>(resourceName)) {
            return existing;
        }
        // 创建并加载资源
        auto resource = CreateResource<T>();
        if (!resource) return nullptr;
        return std::static_pointer_cast<T>(LoadResourceImpl(path, resource, resourceName, lifecycle));
    }

    // 完整加载流程（非模板：供模板 LoadResource 与异步 Loader 共用）
    std::shared_ptr<Resource> LoadResourceImpl(const std::string& path,
                                               std::shared_ptr<Resource> resource,
                                               const std::string& resourceName,
                                               ResourceLifecycle lifecycle = ResourceLifecycle::Game) {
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
        }
        return nullptr;
    }
    
    // 从内存加载资源
        template<typename T>
    std::shared_ptr<T> LoadResourceFromMemory(const void* data,
                                              size_t size,
                                              const std::string& resourceName,
                                              ResourceLifecycle lifecycle = ResourceLifecycle::Game) {
        // 检查资源是否已存在
        if (auto existing = GetResourceAs<T>(resourceName)) {
            return existing;
        }
        // 创建并加载资源
        auto resource = CreateResource<T>();
        if (!resource) return nullptr;
        resource->name = resourceName;
        resource->SetLifecycle(lifecycle);
        // 设置D2D上下文（如果是美术资源）
        if (auto artResource = std::dynamic_pointer_cast<BitmapResource>(resource)) {
            artResource->SetD2DContext(d2dContext);
        }
        // 从内存加载资源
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
    
    // 删除资源（卸载并移出缓存与LRU列表）
    void RemoveResource(const std::string& resourceName) {
        auto it = resources.find(resourceName);
        if (it != resources.end()) {
            it->second->Unload();
            resources.erase(it);
            // 从LRU列表中移除
            auto lruIt = std::find(lruList.begin(), lruList.end(), resourceName);
            if (lruIt != lruList.end()) {
                lruList.erase(lruIt);
            }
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
        template<typename T>
    void PreloadResource(const std::string& path,
                         const std::string& resourceName,
                         ResourceLifecycle lifecycle = ResourceLifecycle::Game) {
        // 异步预加载
        ResourceLoader::GetInstance().QueueLoad<T>(path, resourceName, lifecycle);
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
        template<typename T>
    std::vector<std::shared_ptr<T>> GetResourcesByType() const {
        std::vector<std::shared_ptr<T>> result;
        for (const auto& [name, resource] : resources) {
            if (auto typed = std::dynamic_pointer_cast<T>(resource)) {
                result.push_back(typed);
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
            // 空转保护：一整轮移除未减少内存（全部为 0 字节资源）则终止，避免死循环
            size_t before = totalMemoryUsage;
            // 移除最久未使用的资源
            const std::string& leastUsed = lruList.back();
            RemoveResource(leastUsed);
            if (totalMemoryUsage >= before) break;
        }
    }
    
    // 更新总内存使用
    void UpdateTotalMemoryUsage() {
        totalMemoryUsage = 0;
        for (const auto& [name, resource] : resources) {
            totalMemoryUsage += resource->GetMemoryUsage();
        }
    }
    
    // 创建资源实例（编译期类型派发，无需注册表）
    template<typename T>
    std::shared_ptr<T> CreateResource() {
        return std::make_shared<T>();
    }

    
    std::unordered_map<std::string, std::shared_ptr<Resource>> resources;
    std::list<std::string> lruList; // LRU缓存列表
        size_t cacheSizeLimit = 512 * 1024 * 1024; // 默认512MB缓存限制
    size_t totalMemoryUsage = 0;
    WinRTGraphicsContext* context = nullptr;
    ID2D1DeviceContext* d2dContext = nullptr;
};


// ResourceLoader方法实现
template<typename T>
inline std::shared_ptr<T> ResourceLoader::LoadImmediate(const std::string& path,
                                                        const std::string& resourceName,
                                                        ResourceLifecycle lifecycle) {
    auto& manager = ResourceManager::GetInstance();
    return manager.LoadResource<T>(path, resourceName, lifecycle);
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
        // 按提交时确定的工厂创建实例，再走完整加载（模板派发，无需类型枚举）
        auto resource = task.factory();
        resource = manager.LoadResourceImpl(task.path, resource, task.resourceName, task.lifecycle);
        
        // 调用回调
        if (task.callback) {
            task.callback(resource);
        }
    }
}

// 资源管理命名空间，提供便捷函数
export namespace Resources {
    // 加载资源
    template<typename T>
    inline std::shared_ptr<T> Load(const std::string& path,
                                   const std::string& resourceName) {
        return ResourceManager::GetInstance().LoadResource<T>(path, resourceName);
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
