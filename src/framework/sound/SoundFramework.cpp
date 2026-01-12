module Framework.Sound;

import <iostream>;
import <fstream>;
import <vector>;
import <string>;
import <memory>;
import <unordered_map>;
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
        LOG_INFO_FMT("Music source initialized with file: {}", filePath);
        return true;
    }

    bool Play() override {
        playing = true;
        LOG_INFO_FMT("Music started playing: {}", filePath);
        return true;
    }

    bool Pause() override {
        playing = false;
        LOG_INFO_FMT("Music paused: {}", filePath);
        return true;
    }

    bool Stop() override {
        playing = false;
        LOG_INFO_FMT("Music stopped: {}", filePath);
        return true;
    }

    bool SetVolume(float volume) override {
        this->volume = std::max(0.0f, std::min(1.0f, volume));
        LOG_INFO_FMT("Music volume set to: {}", this->volume);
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
        LOG_INFO_FMT("Music looping set to: {}", this->looping);
    }

    bool FadeIn(float duration) override {
        fadeIn = true;
        fadeOut = false;
        fadeDuration = duration;
        fadeCurrent = 0.0f;
        fadeStartVolume = 0.0f;
        fadeTargetVolume = volume;
        LOG_INFO_FMT("Music fade in started with duration: {}", duration);
        return true;
    }

    bool FadeOut(float duration) override {
        fadeOut = true;
        fadeIn = false;
        fadeDuration = duration;
        fadeCurrent = 0.0f;
        fadeStartVolume = volume;
        fadeTargetVolume = 0.0f;
        LOG_INFO_FMT("Music fade out started with duration: {}", duration);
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
        LOG_INFO_FMT("Sound effect source initialized with file: {}", filePath);
        return true;
    }

    bool Play() override {
        playing = true;
        LOG_INFO_FMT("Sound effect started playing: {}", filePath);
        return true;
    }

    bool Pause() override {
        playing = false;
        LOG_INFO_FMT("Sound effect paused: {}", filePath);
        return true;
    }

    bool Stop() override {
        playing = false;
        LOG_INFO_FMT("Sound effect stopped: {}", filePath);
        return true;
    }

    bool SetVolume(float volume) override {
        this->volume = std::max(0.0f, std::min(1.0f, volume));
        LOG_INFO_FMT("Sound effect volume set to: {}", this->volume);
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
        LOG_INFO_FMT("Sound effect looping set to: {}", this->looping);
    }

    bool PlayOneShot() override {
        playing = true;
        LOG_INFO_FMT("Sound effect played one shot: {}", filePath);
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
        LOG_ERROR("Failed to initialize COM for audio");
        return false;
    }

    if (!InitializeAudioDevice()) {
        LOG_ERROR("Failed to initialize audio device");
        return false;
    }

    initialized = true;
    LOG_INFO("WinRT sound context initialized successfully");
    return true;
}

bool WinRTSoundContext::CreateMusicSource(const std::wstring& filePath, std::unique_ptr<IMusicSource>& musicSource) {
    if (!initialized) {
        LOG_ERROR("Sound context not initialized");
        return false;
    }

    musicSource = std::make_unique<MusicSource>();
    if (!musicSource->Initialize(filePath)) {
        LOG_ERROR_FMT("Failed to initialize music source with file: {}", filePath);
        return false;
    }

    return true;
}

bool WinRTSoundContext::CreateSoundEffectSource(const std::wstring& filePath, std::unique_ptr<ISoundEffectSource>& soundEffectSource) {
    if (!initialized) {
        LOG_ERROR("Sound context not initialized");
        return false;
    }

    soundEffectSource = std::make_unique<SoundEffectSource>();
    if (!soundEffectSource->Initialize(filePath)) {
        LOG_ERROR_FMT("Failed to initialize sound effect source with file: {}", filePath);
        return false;
    }

    return true;
}

bool WinRTSoundContext::SetMasterVolume(float volume) {
    masterVolume = std::max(0.0f, std::min(1.0f, volume));
    LOG_INFO_FMT("Master volume set to: {}", masterVolume);
    return true;
}

float WinRTSoundContext::GetMasterVolume() const {
    return masterVolume;
}

bool WinRTSoundContext::InitializeCOM() {
    // 初始化 COM
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("Failed to initialize COM: {}", hr);
        return false;
    }

    // 初始化 Media Foundation
    hr = MFStartup(MF_VERSION);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("Failed to initialize Media Foundation: {}", hr);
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

    if (FAILED(hr)) {
        LOG_ERROR_FMT("Failed to create MMDeviceEnumerator: {}", hr);
        return false;
    }

    hr = deviceEnumerator->GetDefaultAudioEndpoint(eRender, eConsole, &defaultDevice);
    if (FAILED(hr)) {
        LOG_ERROR_FMT("Failed to get default audio endpoint: {}", hr);
        return false;
    }

    LOG_INFO("Audio device initialized successfully");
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
        LOG_ERROR("Failed to initialize sound context");
        return false;
    }

    musicVolume = 1.0f;
    soundEffectVolume = 1.0f;
    initialized = true;

    LOG_INFO("Audio manager initialized successfully");
    return true;
}

bool AudioManager::Shutdown() {
    if (!initialized) {
        return true;
    }

    soundContext.reset();
    initialized = false;

    LOG_INFO("Audio manager shut down successfully");
    return true;
}

std::unique_ptr<IMusicSource> AudioManager::CreateMusicSource(const std::wstring& filePath) {
    if (!initialized) {
        LOG_ERROR("Audio manager not initialized");
        return nullptr;
    }

    std::unique_ptr<IMusicSource> musicSource;
    if (!soundContext->CreateMusicSource(filePath, musicSource)) {
        LOG_ERROR_FMT("Failed to create music source for file: {}", filePath);
        return nullptr;
    }

    musicSource->SetVolume(musicVolume);
    return musicSource;
}

std::unique_ptr<ISoundEffectSource> AudioManager::CreateSoundEffectSource(const std::wstring& filePath) {
    if (!initialized) {
        LOG_ERROR("Audio manager not initialized");
        return nullptr;
    }

    std::unique_ptr<ISoundEffectSource> soundEffectSource;
    if (!soundContext->CreateSoundEffectSource(filePath, soundEffectSource)) {
        LOG_ERROR_FMT("Failed to create sound effect source for file: {}", filePath);
        return nullptr;
    }

    soundEffectSource->SetVolume(soundEffectVolume);
    return soundEffectSource;
}

bool AudioManager::SetMasterVolume(float volume) {
    if (!initialized) {
        LOG_ERROR("Audio manager not initialized");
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
        LOG_ERROR("Audio manager not initialized");
        return false;
    }

    musicVolume = std::max(0.0f, std::min(1.0f, volume));
    LOG_INFO_FMT("Music volume set to: {}", musicVolume);
    return true;
}

float AudioManager::GetMusicVolume() const {
    return musicVolume;
}

bool AudioManager::SetSoundEffectVolume(float volume) {
    if (!initialized) {
        LOG_ERROR("Audio manager not initialized");
        return false;
    }

    soundEffectVolume = std::max(0.0f, std::min(1.0f, volume));
    LOG_INFO_FMT("Sound effect volume set to: {}", soundEffectVolume);
    return true;
}

float AudioManager::GetSoundEffectVolume() const {
    return soundEffectVolume;
}