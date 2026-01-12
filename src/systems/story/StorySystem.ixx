module;

#include "pch.h"

export module StarSurvivor.Systems.StorySystem;

import Framework;
import <string>;
import <functional>;
import StarSurvivor.Systems.Story.StoryManager;

export class StorySystem {
public:
    static StorySystem& GetInstance() {
        static StorySystem instance;
        return instance;
    }

    void Initialize() {
        storyManager.Initialize();
    }

    void UnlockStoryForLevel(int level) {
        storyManager.UnlockStoryForLevel(level);
    }

    void StartMysteryStory() {
        storyManager.StartMysteryStory();
    }

    void StartStory(const std::string& storyId) {
        storyManager.StartStory(storyId);
    }

    void Update(float deltaTime) {
        storyManager.Update(deltaTime);
    }

    void Render(WinRTGraphicsContext* context) {
        storyManager.Render(context);
    }

    void HandleInput(int mouseX, int mouseY, bool mouseDown) {
        storyManager.HandleInput(mouseX, mouseY, mouseDown);
    }

    bool IsActive() const {
        return storyManager.state != StoryManager::State::Idle;
    }

    void SetOnStoryStartCallback(const std::function<void()>& callback) {
        storyManager.onStoryStart = callback;
    }

    void SetOnStoryEndCallback(const std::function<void()>& callback) {
        storyManager.onStoryEnd = callback;
    }

    void SetOnKnowledgeTestStartCallback(const std::function<void()>& callback) {
        storyManager.onKnowledgeTestStart = callback;
    }

    void SetOnKnowledgeTestEndCallback(const std::function<void()>& callback) {
        storyManager.onKnowledgeTestEnd = callback;
    }

private:
    StorySystem() {}
    StorySystem(const StorySystem&) = delete;
    StorySystem& operator=(const StorySystem&) = delete;

    StoryManager& storyManager = StoryManager::GetInstance();
};