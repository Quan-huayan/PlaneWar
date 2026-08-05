module GameFramework.Components.AnimationComponent;

// AnimationComponent definitions

void AnimationComponent::Update(float deltaTime) {
    if (!currentAnimation || !playing) return;
    currentTime += deltaTime * currentAnimation->speed;
    if (currentTime >= currentAnimation->frames[currentFrame].duration) {
        currentTime = 0;
        currentFrame++;
        if (currentFrame >= static_cast<int>(currentAnimation->frames.size())) {
            if (currentAnimation->looping) {
                currentFrame = 0;
            } else {
                currentFrame = static_cast<int>(currentAnimation->frames.size()) - 1;
                playing = false;
                if (onComplete) onComplete();
            }
        }
        dirty = true;
    }
}

void AnimationComponent::Play(const std::string& animationName) {
    auto it = animations.find(animationName);
    if (it != animations.end()) {
        currentAnimation.reset(&it->second);
        currentFrame = 0;
        currentTime = 0;
        playing = true;
        dirty = true;
    }
}