module;


module Framework.Sound;
import Framework.Platform;

import std;
import Utils;
import Logger;

// 实现 AudioBuffer 类
class AudioBuffer : public IAudioBuffer {
private:
    std::vector<BYTE> data;
    AudioFormat format;

public:
    AudioBuffer(const std::vector<BYTE>& data, const AudioFormat& format)
        : data(data), format(format) {}

    const BYTE* GetData() const override {
        return data.data();
    }

    UINT32 GetSize() const override {
        return static_cast<UINT32>(data.size());
    }

    const AudioFormat& GetFormat() const override {
        return format;
    }
};

// 实现 MusicSource 类
class MusicSource : public IMusicSource {
private:
    std::wstring filePath;
    bool playing;
    bool looping;
    float volume;
    bool fadeIn;
    bool fadeOut;
    float fadeDuration;
    float fadeCurrent;
    float fadeStartVolume;
    float fadeTargetVolume;

public:
    MusicSource()
        : playing(false), looping(false), volume(1.0f),
          fadeIn(false), fadeOut(false), fadeDuration(0.0f),
          fadeCurrent(0.0f), fadeStartVolume(0.0f), fadeTargetVolume(0.0f) {}

    bool Initialize(const std::wstring& filePath) override {
        this->filePath = filePath;
        // 这里可以添加初始化音频文件的代码
        LogInfoFormat("Music source initialized with file: {}", filePath);
        return true;
    }

    bool Play() override {
        playing = true;
        LogInfoFormat("Music started playing: {}", filePath);
        return true;
    }

    bool Pause() override {
        playing = false;
        LogInfoFormat("Music paused: {}", filePath);
        return true;
    }

    bool Stop() override {
        playing = false;
        LogInfoFormat("Music stopped: {}", filePath);
        return true;
    }

    bool SetVolume(float volume) override {
        this->volume = std::max(0.0f, std::min(1.0f, volume));
        LogInfoFormat("Music volume set to: {}", this->volume);
        return true;
    }

    float GetVolume() const override {
        return volume;
    }

    bool IsPlaying() const override {
        return playing;
    }

    bool IsLooping() const override {
        return looping;
    }

    void SetLooping(bool looping) override {
        this->looping = looping;
        LogInfoFormat("Music looping set to: {}", this->looping);
    }

    bool FadeIn(float duration) override {
        fadeIn = true;
        fadeOut = false;
        fadeDuration = duration;
        fadeCurrent = 0.0f;
        fadeStartVolume = 0.0f;
        fadeTargetVolume = volume;
        LogInfoFormat("Music fade in started with duration: {}", duration);
        return true;
    }

    bool FadeOut(float duration) override {
        fadeOut = true;
        fadeIn = false;
        fadeDuration = duration;
        fadeCurrent = 0.0f;
        fadeStartVolume = volume;
        fadeTargetVolume = 0.0f;
        LogInfoFormat("Music fade out started with duration: {}", duration);
        return true;
    }
};

// 实现 SoundEffectSource 类
class SoundEffectSource : public ISoundEffectSource {
private:
    std::wstring filePath;
    bool playing;
    bool looping;
    float volume;

public:
    SoundEffectSource()
        : playing(false), looping(false), volume(1.0f) {}

    bool Initialize(const std::wstring& filePath) override {
        this->filePath = filePath;
        // 这里可以添加初始化音频文件的代码
        //LogInfoFormat("Sound effect source initialized with file: {}", filePath);
        return true;
    }

    bool Play() override {
        playing = true;
        //LogInfoFormat("Sound effect started playing: {}", filePath);
        return true;
    }

    bool Pause() override {
        playing = false;
        //LogInfoFormat("Sound effect paused: {}", filePath);
        return true;
    }

    bool Stop() override {
        playing = false;
        //LogInfoFormat("Sound effect stopped: {}", filePath);
        return true;
    }

    bool SetVolume(float volume) override {
        this->volume = std::max(0.0f, std::min(1.0f, volume));
        //LogInfoFormat("Sound effect volume set to: {}", this->volume);
        return true;
    }

    float GetVolume() const override {
        return volume;
    }

    bool IsPlaying() const override {
        return playing;
    }

    bool IsLooping() const override {
        return looping;
    }

    void SetLooping(bool looping) override {
        this->looping = looping;
        //LogInfoFormat("Sound effect looping set to: {}", this->looping);
    }

    bool PlayOneShot() override {
        playing = true;
        //LogInfoFormat("Sound effect played one shot: {}", filePath);
        // 这里可以添加播放音效的代码
        return true;
    }
};

// 实现 WinRTSoundContext 类
WinRTSoundContext::WinRTSoundContext()
    : initialized(false), masterVolume(1.0f) {}

WinRTSoundContext::~WinRTSoundContext() {
    if (initialized) {
        // 清理资源
    }
}

bool WinRTSoundContext::Initialize() {
    if (initialized) {
        return true;
    }

    if (!InitializeCOM()) {
        LogError("Failed to initialize COM for audio");
        return false;
    }

    if (!InitializeAudioDevice()) {
        LogError("Failed to initialize audio device");
        return false;
    }

    initialized = true;
    LogInfo("WinRT sound context initialized successfully");
    return true;
}

bool WinRTSoundContext::CreateMusicSource(const std::wstring& filePath, std::unique_ptr<IMusicSource>& musicSource) {
    if (!initialized) {
        LogError("Sound context not initialized");
        return false;
    }

    musicSource = std::make_unique<MusicSource>();
    if (!musicSource->Initialize(filePath)) {
        LogErrorFormat("Failed to initialize music source with file: {}", filePath);
        return false;
    }

    return true;
}

bool WinRTSoundContext::CreateSoundEffectSource(const std::wstring& filePath, std::unique_ptr<ISoundEffectSource>& soundEffectSource) {
    if (!initialized) {
        LogError("Sound context not initialized");
        return false;
    }

    soundEffectSource = std::make_unique<SoundEffectSource>();
    if (!soundEffectSource->Initialize(filePath)) {
        LogErrorFormat("Failed to initialize sound effect source with file: {}", filePath);
        return false;
    }

    return true;
}

bool WinRTSoundContext::SetMasterVolume(float volume) {
    masterVolume = std::max(0.0f, std::min(1.0f, volume));
    LogInfoFormat("Master volume set to: {}", masterVolume);
    return true;
}

float WinRTSoundContext::GetMasterVolume() const {
    return masterVolume;
}

bool WinRTSoundContext::InitializeCOM() {
    // 初始化 COM
    // 与图形层一致使用 MTA（主线程已以 COINIT_MULTITHREADED 初始化，STA 会返回 RPC_E_CHANGED_MODE）
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (Failed(hr)) {
        LogErrorFormat("Failed to initialize COM: 0x%08X", hr);
        return false;
    }

    // 初始化 Media Foundation
    hr = MFStartup(MF_VERSION);
    if (Failed(hr)) {
        LogErrorFormat("Failed to initialize Media Foundation: 0x%08X", hr);
        return false;
    }

    return true;
}

bool WinRTSoundContext::InitializeAudioDevice() {
    // 获取默认音频设备
    HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator),
        nullptr,
        CLSCTX_ALL,
        __uuidof(IMMDeviceEnumerator),
        (void**)&deviceEnumerator
    );

    if (Failed(hr)) {
        LogErrorFormat("Failed to create MMDeviceEnumerator: {}", hr);
        return false;
    }

    hr = deviceEnumerator->GetDefaultAudioEndpoint(eRender, eConsole, &defaultDevice);
    if (Failed(hr)) {
        LogErrorFormat("Failed to get default audio endpoint: {}", hr);
        return false;
    }

    LogInfo("Audio device initialized successfully");
    return true;
}

// 实现 AudioManager 类
AudioManager& AudioManager::GetInstance() {
    static AudioManager instance;
    return instance;
}

bool AudioManager::Initialize() {
    if (initialized) {
        return true;
    }

    soundContext = std::make_unique<WinRTSoundContext>();
    if (!soundContext->Initialize()) {
        LogError("Failed to initialize sound context");
        return false;
    }

    musicVolume = 1.0f;
    soundEffectVolume = 1.0f;
    initialized = true;

    LogInfo("Audio manager initialized successfully");
    return true;
}

bool AudioManager::Shutdown() {
    if (!initialized) {
        return true;
    }

    soundContext.reset();
    initialized = false;

    LogInfo("Audio manager shut down successfully");
    return true;
}

std::unique_ptr<IMusicSource> AudioManager::CreateMusicSource(const std::wstring& filePath) {
    if (!initialized) {
        LogError("Audio manager not initialized");
        return nullptr;
    }

    std::unique_ptr<IMusicSource> musicSource;
    if (!soundContext->CreateMusicSource(filePath, musicSource)) {
        LogErrorFormat("Failed to create music source for file: {}", filePath);
        return nullptr;
    }

    musicSource->SetVolume(musicVolume);
    return musicSource;
}

std::unique_ptr<ISoundEffectSource> AudioManager::CreateSoundEffectSource(const std::wstring& filePath) {
    if (!initialized) {
        LogError("Audio manager not initialized");
        return nullptr;
    }

    std::unique_ptr<ISoundEffectSource> soundEffectSource;
    if (!soundContext->CreateSoundEffectSource(filePath, soundEffectSource)) {
        LogErrorFormat("Failed to create sound effect source for file: {}", filePath);
        return nullptr;
    }

    soundEffectSource->SetVolume(soundEffectVolume);
    return soundEffectSource;
}

bool AudioManager::SetMasterVolume(float volume) {
    if (!initialized) {
        LogError("Audio manager not initialized");
        return false;
    }

    return soundContext->SetMasterVolume(volume);
}

float AudioManager::GetMasterVolume() const {
    if (!initialized) {
        return 1.0f;
    }

    return soundContext->GetMasterVolume();
}

bool AudioManager::SetMusicVolume(float volume) {
    if (!initialized) {
        LogError("Audio manager not initialized");
        return false;
    }

    musicVolume = std::max(0.0f, std::min(1.0f, volume));
    LogInfoFormat("Music volume set to: {}", musicVolume);
    return true;
}

float AudioManager::GetMusicVolume() const {
    return musicVolume;
}

bool AudioManager::SetSoundEffectVolume(float volume) {
    if (!initialized) {
        LogError("Audio manager not initialized");
        return false;
    }

    soundEffectVolume = std::max(0.0f, std::min(1.0f, volume));
    LogInfoFormat("Sound effect volume set to: {}", soundEffectVolume);
    return true;
}

float AudioManager::GetSoundEffectVolume() const {
    return soundEffectVolume;
}