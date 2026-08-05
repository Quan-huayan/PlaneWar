// GameRenderPass.ixx — 游戏渲染通道
// 收编伪装成 UI 视图的游戏渲染（背景星空/世界/敌人血条/特效），
// 由 GameScene::RenderGame 调用；UI 视图系统只保留 HUD 与弹窗
export module StarSurvivor.Systems.GameRenderPass;

import std;

import Framework;
import GameFramework.Components.CameraComponent;

// 游戏渲染通道（单例：星空背景全局共享，RenderPrepareEvent 只订阅一次）
export class GameRenderPass {
public:
    static GameRenderPass& GetInstance() {
        static GameRenderPass instance;
        return instance;
    }

    void Initialize();
    void Render(WinRTGraphicsContext* context);
    // 仅渲染星空背景（开始/选关菜单场景使用）
    void RenderBackground(WinRTGraphicsContext* context);

private:
    GameRenderPass() = default;

private:
    // 星空背景（原 BackgroundView）
    struct Star {
        float x, y, brightness;
    };
    void InitializeStars(int starCount, float windowWidth, float windowHeight);
    void RenderBackgroundInternal(WinRTGraphicsContext* context);
    void RenderPrepare(WinRTGraphicsContext* context);

    // 世界渲染（原 GameView：RenderSystem）
    void RenderWorld(WinRTGraphicsContext* context, const std::shared_ptr<CameraComponent>& camera);

    // 敌人/Boss 血条（原 HealthBarView）
    void RenderEnemyHealthBars(WinRTGraphicsContext* context, const std::shared_ptr<CameraComponent>& camera);
    void RenderBossHealthBars(WinRTGraphicsContext* context, const std::shared_ptr<CameraComponent>& camera);

    // 特效（原 EffectView）
    void RenderExplosions(WinRTGraphicsContext* context);
    void RenderParticleEffects(WinRTGraphicsContext* context);
    void RenderFlashEffects(WinRTGraphicsContext* context);

    // 星空状态
    std::vector<Star> stars;
    bool isStarReady = false;
    int starListID = -1;
    std::mt19937_64 rng;
    float lastWidth = 0.0f;
    float lastHeight = 0.0f;
    bool eventSubscribed = false;

    // 血条参数
    float healthBarHeight = 4.0f;
    float healthBarPadding = 2.0f;
    float bossHealthBarHeight = 8.0f;
    float bossHealthBarPadding = 4.0f;
};
