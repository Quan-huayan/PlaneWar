module;
#include "../../pch.h"

export module Framework.Sound;

import <iostream>;
import <memory>;
import <vector>;
import <string>;
import <unordered_map>;
import Utils;
import Logger;

// 音频格式定义
export struct AudioFormat {
    WORD  wFormatTag;
    WORD  nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD  nBlockAlign;
    WORD  wBitsPerSample;
    WORD  cbSize;
};

// 音频缓冲区接口
export class IAudioBuffer {
public:
    virtual ~IAudioBuffer() = default;
    virtual const BYTE* GetData() const = 0;
    virtual UINT32 GetSize() const = 0;
    virtual const AudioFormat& GetFormat() const = 0;
};

// 音频源接口
export class IAudioSource {
public:
    virtual ~IAudioSource() = default;
    virtual bool Initialize(const std::wstring& filePath) = 0;
    virtual bool Play() = 0;
    virtual bool Pause() = 0;
    virtual bool Stop() = 0;
    virtual bool SetVolume(float volume) = 0;
    virtual float GetVolume() const = 0;
    virtual bool IsPlaying() const = 0;
    virtual bool IsLooping() const = 0;
    virtual void SetLooping(bool looping) = 0;
};

// 音乐源接口
export class IMusicSource : public IAudioSource {
public:
    virtual ~IMusicSource() = default;
    virtual bool FadeIn(float duration) = 0;
    virtual bool FadeOut(float duration) = 0;
};

// 音效源接口
export class ISoundEffectSource : public IAudioSource {
public:
    virtual ~ISoundEffectSource() = default;
    virtual bool PlayOneShot() = 0;
};

// 音频设备接口
export class IAudioDevice {
public:
    virtual ~IAudioDevice() = default;
    virtual bool Initialize() = 0;
    virtual bool PlayAudio(const IAudioBuffer* buffer) = 0;
    virtual bool SetMasterVolume(float volume) = 0;
    virtual float GetMasterVolume() const = 0;
};

// WinRT 音频上下文
export class WinRTSoundContext {
public:
    WinRTSoundContext();
    ~WinRTSoundContext();
    
    bool Initialize();
    bool CreateMusicSource(const std::wstring& filePath, std::unique_ptr<IMusicSource>& musicSource);
    bool CreateSoundEffectSource(const std::wstring& filePath, std::unique_ptr<ISoundEffectSource>& soundEffectSource);
    bool SetMasterVolume(float volume);
    float GetMasterVolume() const;
    
private:
    bool initialized;
    float masterVolume;
    
    // COM 接口
    Microsoft::WRL::ComPtr<IMMDeviceEnumerator> deviceEnumerator;
    Microsoft::WRL::ComPtr<IMMDevice> defaultDevice;
    Microsoft::WRL::ComPtr<IAudioClient> audioClient;
    
    bool InitializeCOM();
    bool InitializeAudioDevice();
};

// 音频管理器
export class AudioManager {
public:
    static AudioManager& GetInstance();
    
    bool Initialize();
    bool Shutdown();
    
    std::unique_ptr<IMusicSource> CreateMusicSource(const std::wstring& filePath);
    std::unique_ptr<ISoundEffectSource> CreateSoundEffectSource(const std::wstring& filePath);
    
    bool SetMasterVolume(float volume);
    float GetMasterVolume() const;
    
    bool SetMusicVolume(float volume);
    float GetMusicVolume() const;
    
    bool SetSoundEffectVolume(float volume);
    float GetSoundEffectVolume() const;
    
private:
    AudioManager() = default;
    ~AudioManager() = default;
    
    std::unique_ptr<WinRTSoundContext> soundContext;
    float musicVolume;
    float soundEffectVolume;
    
    bool initialized;
};

// 音频资源类型
export enum class AudioResourceType {
    Music,
    SoundEffect
};

// 音频资源描述符
export struct AudioResourceDesc {
    std::wstring filePath;
    AudioResourceType type;
    bool looping;
    float volume;
};