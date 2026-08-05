module;


export module StarSurvivor.Game.Views.StoryView;
import GameFramework.UI.HUDState;

import std;

import Framework;
import GameFramework.UI.Views.BaseView;

export class StoryView : public BaseView
{
private:
    std::string fullText;       // 完整文本
    std::string displayedText;  // 当前显示的文本
    float textSpeed;            // 文本显示速度（字/秒）
    float elapsedTime;          // 累计时间
    size_t currentIndex;        // 当前显示的字符索引
    bool isComplete;            // 文本是否完全显示
    bool skipAnimation;         // 是否跳过动画
    std::function<void()> onTextComplete; // 文本显示完成回调

public:
    StoryView() : BaseView()
    {
        textSpeed = 30.0f; // 默认速度：每秒30字
        elapsedTime = 0.0f;
        currentIndex = 0;
        isComplete = false;
        skipAnimation = false;
    }

    void SetText(const std::string& text)
    {
        fullText = text;
        displayedText.clear();
        currentIndex = 0;
        elapsedTime = 0.0f;
        isComplete = false;
        skipAnimation = false;
    }

    void SetTextSpeed(float speed)
    {
        textSpeed = speed;
    }

    void SetOnTextCompleteCallback(const std::function<void()>& callback)
    {
        onTextComplete = callback;
    }

    void SkipAnimation()
    {
        skipAnimation = true;
        displayedText = fullText;
        currentIndex = fullText.size();
        isComplete = true;
        if (onTextComplete) {
            onTextComplete();
        }
    }

    bool IsTextComplete() const
    {
        return isComplete;
    }

    std::string GetDisplayedText() const
    {
        return displayedText;
    }

    void Update(float deltaTime) override
    {
        if (isComplete || fullText.empty()) return;

        if (skipAnimation) {
            displayedText = fullText;
            currentIndex = fullText.size();
            isComplete = true;
            if (onTextComplete) {
                onTextComplete();
            }
            return;
        }

        elapsedTime += deltaTime;
        size_t targetIndex = static_cast<size_t>(elapsedTime * textSpeed);

        if (targetIndex >= fullText.size()) {
            displayedText = fullText;
            currentIndex = fullText.size();
            isComplete = true;
            if (onTextComplete) {
                onTextComplete();
            }
        } else if (targetIndex > currentIndex) {
            displayedText = fullText.substr(0, targetIndex);
            currentIndex = targetIndex;
        }
    }

    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator, const HUDState& hudState) override
    {
        // 这里只是实现文本的逐个显示逻辑
        // 具体的渲染会由StorySystem调用
        return;
    }

    void HandleInput(int mouseX, int mouseY, bool mouseDown)
    {
        if (mouseDown && !isComplete) {
            SkipAnimation();
        }
    }

    void Reset()
    {
        displayedText.clear();
        currentIndex = 0;
        elapsedTime = 0.0f;
        isComplete = false;
        skipAnimation = false;
    }
};
