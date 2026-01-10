export module StarSurvivor.Components.AnimationComponent;

import <string>;
import <vector>;
import <unordered_map>;
import <functional>;
import Utils;

import Framework;

export class AnimationComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Animation"; }

    struct AnimationFrame { RectF sourceRect; float duration; };
    struct Animation { std::string name; std::vector<AnimationFrame> frames; bool looping = true; float speed = 1.0f; };

    void Update(float deltaTime);
    void Play(const std::string& animationName);
    void Stop() { playing = false; }

    void AddAnimation(const Animation& animation) 
        { animations[animation.name] = animation; }
    RectF GetCurrentFrameRect() const {
        if (!currentAnimation || currentAnimation->frames.empty()) return RectF(0,0,0,0);
        return currentAnimation->frames[currentFrame].sourceRect;
    }
    bool IsDirty() const { return dirty; }
    void ClearDirty() { dirty = false; }

    std::function<void()> onComplete;

private:
    std::unordered_map<std::string, Animation> animations;
    Animation* currentAnimation = nullptr;
    int currentFrame = 0;
    float currentTime = 0;
    bool playing = false;
    bool dirty = false;
};
