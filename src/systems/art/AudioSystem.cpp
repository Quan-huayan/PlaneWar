module StarSurvivor.Systems.AudioSystem;

import <memory>;
import <vector>;
import <string>;
import Framework;
import Framework.Sound;
import StarSurvivor.Components.AudioComponent;
import Logger;

void AudioSystem::Initialize() {
    auto& audioManager = AudioManager::GetInstance();
    if (!audioManager.Initialize()) {
        LOG_ERROR("Failed to initialize audio manager");
        return;
    }

    initialized = true;
    LOG_INFO("Audio system initialized successfully");
}

void AudioSystem::Update(float deltaTime) {
    if (!initialized) {
        return;
    }

    // 这里可以添加音频系统的更新逻辑，例如处理淡入淡出效果
}

void AudioSystem::Shutdown() {
    if (!initialized) {
        return;
    }

    // 停止所有音频
    StopMusic();
    for (auto& soundEffect : soundEffects) {
        soundEffect->Stop();
    }
    soundEffects.clear();

    auto& audioManager = AudioManager::GetInstance();
    audioManager.Shutdown();

    initialized = false;
    LOG_INFO("Audio system shut down successfully");
}

std::shared_ptr<MusicComponent> AudioSystem::CreateMusic(const std::wstring& filePath) {
    if (!initialized) {
        LOG_ERROR("Audio system not initialized");
        return nullptr;
    }

    auto music = std::make_shared<MusicComponent>(filePath);
    music->SetVolume(musicVolume);
    return music;
}

void AudioSystem::PlayMusic(const std::wstring& filePath) {
    if (!initialized) {
        LOG_ERROR("Audio system not initialized");
        return;
    }

    // 停止当前播放的音乐
    if (currentMusic) {
        currentMusic->Stop();
    }

    // 创建并播放新音乐
    currentMusic = CreateMusic(filePath);
    if (currentMusic) {
        currentMusic->Play();
        LOG_INFO_FMT("Playing music: {}", filePath);
    } else {
        LOG_ERROR_FMT("Failed to play music: {}", filePath);
    }
}

void AudioSystem::StopMusic() {
    if (currentMusic) {
        currentMusic->Stop();
        LOG_INFO("Music stopped");
    }
}

void AudioSystem::PauseMusic() {
    if (currentMusic) {
        currentMusic->Pause();
        LOG_INFO("Music paused");
    }
}

void AudioSystem::ResumeMusic() {
    if (currentMusic) {
        currentMusic->Play();
        LOG_INFO("Music resumed");
    }
}

void AudioSystem::SetMusicVolume(float volume) {
    musicVolume = std::max(0.0f, std::min(1.0f, volume));
    
    if (currentMusic) {
        currentMusic->SetVolume(musicVolume);
    }
    
    auto& audioManager = AudioManager::GetInstance();
    audioManager.SetMusicVolume(musicVolume);
    
    LOG_INFO_FMT("Music volume set to: {}", musicVolume);
}

float AudioSystem::GetMusicVolume() const {
    return musicVolume;
}

std::shared_ptr<SoundEffectComponent> AudioSystem::CreateSoundEffect(const std::wstring& filePath) {
    if (!initialized) {
        LOG_ERROR("Audio system not initialized");
        return nullptr;
    }

    auto soundEffect = std::make_shared<SoundEffectComponent>(filePath);
    soundEffect->SetVolume(soundEffectVolume);
    soundEffects.push_back(soundEffect);
    return soundEffect;
}

void AudioSystem::PlaySoundEffect(const std::wstring& filePath) {
    if (!initialized) {
        LOG_ERROR("Audio system not initialized");
        return;
    }

    // 查找或创建音效组件
    auto soundEffect = FindSoundEffect(filePath);
    if (!soundEffect) {
        soundEffect = CreateSoundEffect(filePath);
    }

    if (soundEffect) {
        soundEffect->PlayOneShot();
        LOG_INFO_FMT("Playing sound effect: {}", filePath);
    } else {
        LOG_ERROR_FMT("Failed to play sound effect: {}", filePath);
    }
}

void AudioSystem::SetSoundEffectVolume(float volume) {
    soundEffectVolume = std::max(0.0f, std::min(1.0f, volume));
    
    for (auto& soundEffect : soundEffects) {
        soundEffect->SetVolume(soundEffectVolume);
    }
    
    auto& audioManager = AudioManager::GetInstance();
    audioManager.SetSoundEffectVolume(soundEffectVolume);
    
    LOG_INFO_FMT("Sound effect volume set to: {}", soundEffectVolume);
}

float AudioSystem::GetSoundEffectVolume() const {
    return soundEffectVolume;
}

void AudioSystem::SetMasterVolume(float volume) {
    masterVolume = std::max(0.0f, std::min(1.0f, volume));
    
    auto& audioManager = AudioManager::GetInstance();
    audioManager.SetMasterVolume(masterVolume);
    
    LOG_INFO_FMT("Master volume set to: {}", masterVolume);
}

float AudioSystem::GetMasterVolume() const {
    return masterVolume;
}

std::shared_ptr<SoundEffectComponent> AudioSystem::FindSoundEffect(const std::wstring& filePath) {
    for (auto& soundEffect : soundEffects) {
        if (soundEffect->GetFilePath() == filePath) {
            return soundEffect;
        }
    }
    return nullptr;
}