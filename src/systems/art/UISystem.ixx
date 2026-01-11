// UISystem.ixx
export module StarSurvivor.Systems.UISystem;

#define STARSURVIVOR_SHOW_DEBUG_INFO
#ifdef STARSURVIVOR_SHOW_DEBUG_INFO
const bool STARSURVIVOR_DEFAULT_SHOW_DEBUG_INFO = true;
#else
const bool STARSURVIVOR_DEFAULT_SHOW_DEBUG_INFO = false;
#endif

import <memory>;
import <vector>;
import Framework;
import StarSurvivor.Systems.UpgradeTypes;
import StarSurvivor.Components.GameStateComponent;
import StarSurvivor.Game.Views;

// UI系统
export class UISystem : public ECS::System {
public:
    void Initialize() override;
    void Update(float deltaTime) override;
    void Show(WinRTGraphicsContext *context);
    
    // 动态管理视图的方法
    void AddView(std::shared_ptr<BaseView> view);
    void RemoveView(std::shared_ptr<BaseView> view);
    void ClearAllViews();
    size_t GetViewCount() const;
    
    // 鼠标事件处理方法
    void HandleMouseClick(float x, float y, int button);
    void HandleMouseMove(float x, float y);
    void HandleMouseRelease(float x, float y, int button);
    
private:
    // 记录当前鼠标所在的视图
    std::shared_ptr<BaseView> currentMouseView = nullptr;
};