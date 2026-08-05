export module StarSurvivor.Systems.AudioSystem;

import std;

import Framework;
import Utils;
import Framework.Sound;
import StarSurvivor.Components.AudioComponent;

// 音频系统
export class AudioSystem : public ECS::System {
public:
    void Initialize() override;
    void Update(float deltaTime) override;
    void Shutdown() override;
    
    // 音乐管理
    std::shared_ptr<MusicComponent> CreateMusic(const std::wstring& filePath);
    // 按资产 ID 播放/创建（路径经 ResourceManifest 动态解析，消灭硬编码路径）
    void PlayMusicByAsset(AssetId assetId);
    std::shared_ptr<SoundEffectComponent> CreateSoundEffectByAsset(AssetId assetId);
    void PlayMusic(const std::wstring& filePath);
    void StopMusic();
    void PauseMusic();
    void ResumeMusic();
    void SetMusicVolume(float volume);
    float GetMusicVolume() const;
    
    // 音效管理
    std::shared_ptr<SoundEffectComponent> CreateSoundEffect(const std::wstring& filePath);
    void PlaySoundEffect(const std::wstring& filePath);
    void SetSoundEffectVolume(float volume);
    float GetSoundEffectVolume() const;
    
    // 主音量管理
    void SetMasterVolume(float volume);
    float GetMasterVolume() const;
    
private:
    bool initialized = false;
    std::shared_ptr<MusicComponent> currentMusic;
    std::vector<std::shared_ptr<SoundEffectComponent>> soundEffects;
    float musicVolume = 1.0f;
    float soundEffectVolume = 1.0f;
    float masterVolume = 1.0f;
    
    // 查找音效组件
    std::shared_ptr<SoundEffectComponent> FindSoundEffect(const std::wstring& filePath);
};