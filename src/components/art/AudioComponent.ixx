export module StarSurvivor.Components.AudioComponent;

import <memory>;
import <string>;
import Framework;
import Framework.Sound;

// 音频组件基类
export class AudioComponent {
public:
    virtual ~AudioComponent() = default;
    
    virtual void Play() = 0;
    virtual void Pause() = 0;
    virtual void Stop() = 0;
    virtual bool IsPlaying() const = 0;
    
    void SetVolume(float volume) {
        this->volume = std::max(0.0f, std::min(1.0f, volume));
    }
    
    float GetVolume() const {
        return volume;
    }
    
    void SetLooping(bool looping) {
        this->looping = looping;
    }
    
    bool IsLooping() const {
        return looping;
    }
    
protected:
    float volume = 1.0f;
    bool looping = false;
};

// 音乐组件
export class MusicComponent : public AudioComponent {
public:
    MusicComponent(const std::wstring& filePath) : filePath(filePath) {
        auto& audioManager = AudioManager::GetInstance();
        musicSource = audioManager.CreateMusicSource(filePath);
    }
    
    void Play() override {
        if (musicSource) {
            musicSource->SetVolume(volume);
            musicSource->SetLooping(looping);
            musicSource->Play();
        }
    }
    
    void Pause() override {
        if (musicSource) {
            musicSource->Pause();
        }
    }
    
    void Stop() override {
        if (musicSource) {
            musicSource->Stop();
        }
    }
    
    bool IsPlaying() const override {
        if (musicSource) {
            return musicSource->IsPlaying();
        }
        return false;
    }
    
    void FadeIn(float duration) {
        if (musicSource) {
            musicSource->FadeIn(duration);
        }
    }
    
    void FadeOut(float duration) {
        if (musicSource) {
            musicSource->FadeOut(duration);
        }
    }
    
    const std::wstring& GetFilePath() const {
        return filePath;
    }
    
private:
    std::wstring filePath;
    std::unique_ptr<IMusicSource> musicSource;
};

// 音效组件
export class SoundEffectComponent : public AudioComponent {
public:
    SoundEffectComponent(const std::wstring& filePath) : filePath(filePath) {
        auto& audioManager = AudioManager::GetInstance();
        soundEffectSource = audioManager.CreateSoundEffectSource(filePath);
    }
    
    void Play() override {
        if (soundEffectSource) {
            soundEffectSource->SetVolume(volume);
            soundEffectSource->SetLooping(looping);
            soundEffectSource->Play();
        }
    }
    
    void Pause() override {
        if (soundEffectSource) {
            soundEffectSource->Pause();
        }
    }
    
    void Stop() override {
        if (soundEffectSource) {
            soundEffectSource->Stop();
        }
    }
    
    bool IsPlaying() const override {
        if (soundEffectSource) {
            return soundEffectSource->IsPlaying();
        }
        return false;
    }
    
    void PlayOneShot() {
        if (soundEffectSource) {
            soundEffectSource->SetVolume(volume);
            soundEffectSource->PlayOneShot();
        }
    }
    
    const std::wstring& GetFilePath() const {
        return filePath;
    }
    
private:
    std::wstring filePath;
    std::unique_ptr<ISoundEffectSource> soundEffectSource;
};