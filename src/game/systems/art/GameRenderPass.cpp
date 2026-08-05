// GameRenderPass.cpp — 游戏渲染通道实现（背景/世界/血条/特效）
module StarSurvivor.Systems.GameRenderPass;

import std;

import Logger;
import Utils;
import Framework;
import StarSurvivor.Events;
import StarSurvivor.Systems.RenderSystem;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.CameraComponent;
import StarSurvivor.Components.PropertyComponent;
import StarSurvivor.Components.EnemyComponent;
import StarSurvivor.Components.BossComponent;
import StarSurvivor.Components.ExplosionComponent;
import StarSurvivor.Components.ParticleEffectComponent;
import StarSurvivor.Components.FlashEffectComponent;

void GameRenderPass::Initialize() {
    // 订阅渲染准备事件（星空预渲染到 draw list 缓存；单例只订阅一次）
    if (eventSubscribed) return;
    eventSubscribed = true;
    ECS::GetCoordinator().GetEventManager().Subscribe<RenderPrepareEvent>(
        [this](ECS::EntityID, std::shared_ptr<RenderPrepareEvent> event) {
            this->RenderPrepare(event->context.get());
        });
}

void GameRenderPass::Render(WinRTGraphicsContext* context) {
    if (!context) return;

    // 窗口尺寸变化时重新生成星空
    if (context->GetWidth() != lastWidth || context->GetHeight() != lastHeight) {
        lastWidth = static_cast<float>(context->GetWidth());
        lastHeight = static_cast<float>(context->GetHeight());
        InitializeStars(15000, lastWidth, lastHeight);
    }

    // 背景 → 世界 → 血条 → 特效
    RenderBackgroundInternal(context);

    auto cameraEntities = ECS::GetCoordinator().GetEntitiesWithComponents<CameraComponent>();
    if (!cameraEntities.empty()) {
        auto camera = ECS::GetCoordinator().GetComponent<CameraComponent>(cameraEntities[0]);
        RenderWorld(context, camera);
        RenderEnemyHealthBars(context, camera);
        RenderBossHealthBars(context, camera);
    }

    RenderExplosions(context);
    RenderParticleEffects(context);
    RenderFlashEffects(context);
}

// ===== 星空背景（原 BackgroundView） =====

void GameRenderPass::RenderPrepare(WinRTGraphicsContext* context) {
    if (!isStarReady) {
        context->BeginDrawList();
        for (const auto& p : stars) {
            context->FillRectangle(RectF(p.x, p.y, p.x + 1, p.y + 1), ColorF(1.0f, 1.0f, 1.0f));
        }
        context->ExecuteCommands();
        starListID = context->EndDrawList();
        if (-1 != starListID) isStarReady = true;
    }
}

void GameRenderPass::RenderBackground(WinRTGraphicsContext* context) {
    // 菜单场景专用：仅在尺寸变化时生成星空，然后渲染背景
    if (context->GetWidth() != lastWidth || context->GetHeight() != lastHeight) {
        lastWidth = static_cast<float>(context->GetWidth());
        lastHeight = static_cast<float>(context->GetHeight());
        InitializeStars(15000, lastWidth, lastHeight);
    }
    RenderBackgroundInternal(context);
}

void GameRenderPass::RenderBackgroundInternal(WinRTGraphicsContext* context) {
    context->FillRectangle(RectF(0, 0, lastWidth, lastHeight), ColorF(0.039f, 0.039f, 0.118f));
    if (!isStarReady) {
        for (const auto& p : stars) {
            context->FillRectangle(RectF(p.x, p.y, p.x + 1, p.y + 1), ColorF(1.0f, 1.0f, 1.0f));
        }
        ECS::GetCoordinator().GetEventManager().Emit<RenderPrepareEvent>(0, context);
    } else {
        context->DrawList(starListID);
    }
}

void GameRenderPass::InitializeStars(int starCount, float windowWidth, float windowHeight) {
    isStarReady = false;
    stars.clear();
    stars.reserve(starCount);

    if (windowWidth < 400) windowWidth = 400;
    if (windowHeight < 300) windowHeight = 300;

    std::random_device rd;
    rng.seed(rd());

    // 1. 银河中心区域（密集、明亮的核心）: 15%
    int count = starCount * 15 / 100;
    {
        float centerX = windowWidth * (0.25f + 0.02f * std::sin(rng() % 1000 / 1000.0f));
        float centerY = windowHeight * (0.35f + 0.02f * std::cos(rng() % 1000 / 1000.0f));

        std::normal_distribution<float> distRadius(0.0f, std::min(windowWidth, windowHeight) * 0.15f);
        std::uniform_real_distribution<float> distAngle(0.0f, 2.0f * 3.1415926f);
        std::exponential_distribution<float> distBrightness(2.0f);

        for (int i = 0; i < count; ++i) {
            float radius = std::abs(distRadius(rng)) * (0.2f + 0.8f * (rng() % 1000) / 1000.0f);
            float angle = distAngle(rng);

            float x = centerX + radius * std::cos(angle);
            float y = centerY + radius * std::sin(angle);

            if (x < 0 || x >= windowWidth || y < 0 || y >= windowHeight) {
                continue;
            }

            float brightness = 0.2f + 0.8f * distBrightness(rng);
            brightness *= std::exp(-radius / (std::min(windowWidth, windowHeight) * 0.1f));
            brightness = std::clamp(brightness, 0.3f, 1.0f);

            stars.push_back({x, y, brightness});
        }
    }

    // 2. 银河旋臂: 30%
    count = starCount * 30 / 100;
    {
        float centerX = windowWidth * 0.25f;
        float centerY = windowHeight * 0.35f;
        float maxRadius = std::min(windowWidth, windowHeight) * 0.45f;

        constexpr int armCount = 6;
        std::uniform_int_distribution<int> distArm(0, armCount - 1);

        for (int i = 0; i < count; ++i) {
            int armIndex = distArm(rng);
            float armOffset = (armIndex * 2.0f * 3.1415926f) / armCount;

            float t = std::uniform_real_distribution<float>(0.0f, 1.0f)(rng);
            float radius = maxRadius * (0.1f + 0.9f * t * t);

            float angle = armOffset + 3.0f * std::log(1.0f + radius / (maxRadius * 0.1f));

            std::normal_distribution<float> distRadialOffset(0.0f, maxRadius * 0.02f);
            std::normal_distribution<float> distAngularOffset(0.0f, 0.2f);

            radius += distRadialOffset(rng);
            angle += distAngularOffset(rng);

            float x = centerX + radius * std::cos(angle);
            float y = centerY + radius * std::sin(angle);

            if (x < 0 || x >= windowWidth || y < 0 || y >= windowHeight) {
                continue;
            }

            float brightness = 0.1f + 0.9f * std::uniform_real_distribution<float>(0.0f, 1.0f)(rng);
            brightness *= 0.7f + 0.3f * std::sin(angle * 3.0f);
            brightness = std::clamp(brightness, 0.1f, 1.0f);

            stars.push_back({x, y, brightness});
        }
    }

    // 3. 随机背景星星: 40%
    count = starCount * 40 / 100;
    {
        std::uniform_real_distribution<float> distX(0.0f, windowWidth);
        std::uniform_real_distribution<float> distY(0.0f, windowHeight);

        std::exponential_distribution<float> distBrightness(3.0f);

        for (int i = 0; i < count; ++i) {
            float x = distX(rng);
            float y = distY(rng);

            float dx = x - windowWidth * 0.25f;
            float dy = y - windowHeight * 0.35f;
            float distFromCenter = std::hypot(dx, dy);

            if (distFromCenter < std::min(windowWidth, windowHeight) * 0.3f) {
                if ((rng() % 100) < 70) {
                    continue;
                }
            }

            float brightness = distBrightness(rng);
            brightness = std::clamp(brightness, 0.05f, 1.0f);

            stars.push_back({x, y, brightness});
        }
    }

    // 4. 星团: 15%
    count = starCount * 15 / 100;
    {
        int numClusters = 8 + (rng() % 8);

        for (int clusterIdx = 0; clusterIdx < numClusters; ++clusterIdx) {
            float centerX, centerY;
            bool validPosition = false;

            for (int attempt = 0; attempt < 10 && !validPosition; ++attempt) {
                centerX = std::uniform_real_distribution<float>(
                    windowWidth * 0.05f, windowWidth * 0.95f)(rng);
                centerY = std::uniform_real_distribution<float>(
                    windowHeight * 0.05f, windowHeight * 0.95f)(rng);

                float dx = centerX - windowWidth * 0.25f;
                float dy = centerY - windowHeight * 0.35f;
                float dist = std::hypot(dx, dy);

                if (dist > std::min(windowWidth, windowHeight) * 0.35f) {
                    validPosition = true;
                }
            }

            if (!validPosition) continue;

            float clusterSize = std::min(windowWidth, windowHeight) *
                               (0.01f + 0.04f * (rng() % 1000) / 1000.0f);
            int starsInCluster = 5 + (rng() % 20);

            std::normal_distribution<float> distOffset(0.0f, clusterSize);
            std::uniform_real_distribution<float> distClusterBrightness(0.2f, 1.0f);

            for (int i = 0; i < starsInCluster; ++i) {
                float x = centerX + distOffset(rng);
                float y = centerY + distOffset(rng);

                if (x < 0 || x >= windowWidth || y < 0 || y >= windowHeight) {
                    continue;
                }

                float distance = std::hypot(x - centerX, y - centerY);
                float normalizedDist = distance / clusterSize;

                float brightness = distClusterBrightness(rng) * std::exp(-normalizedDist * 2.0f);
                brightness = std::clamp(brightness, 0.1f, 1.0f);

                stars.push_back({x, y, brightness});
            }
        }
    }

    // 5. 特别亮的星星: 额外添加
    {
        int brightStarCount = std::min(20, starCount / 50);

        std::uniform_real_distribution<float> distX(0.0f, windowWidth);
        std::uniform_real_distribution<float> distY(0.0f, windowHeight);

        for (int i = 0; i < brightStarCount; ++i) {
            float x = distX(rng);
            float y = distY(rng);

            float dx = x - windowWidth * 0.25f;
            float dy = y - windowHeight * 0.35f;
            float dist = std::hypot(dx, dy);

            if (dist < std::min(windowWidth, windowHeight) * 0.2f) {
                continue;
            }

            float brightness = 0.8f + 0.2f * (rng() % 1000) / 1000.0f;

            stars.push_back({x, y, brightness});
        }
    }

    // 按亮度排序，亮星在后渲染（覆盖暗星）
    std::sort(stars.begin(), stars.end(),
        [](const Star& a, const Star& b) {
            return a.brightness < b.brightness;
        });
}

// ===== 世界渲染（原 GameView：RenderSystem） =====

void GameRenderPass::RenderWorld(WinRTGraphicsContext* context, const std::shared_ptr<CameraComponent>& camera) {
    ECS::GetCoordinator().GetSystemManager().GetSystem<RenderSystem>()->Render(context, camera);
}

// ===== 敌人/Boss 血条（原 HealthBarView） =====

void GameRenderPass::RenderEnemyHealthBars(WinRTGraphicsContext* context, const std::shared_ptr<CameraComponent>& camera) {
    auto& coordinator = ECS::GetCoordinator();
    auto enemyEntities = coordinator.GetEntitiesWithComponents<PropertyComponent, EnemyComponent, TransformComponent>();

    for (auto entity : enemyEntities) {
        auto property = coordinator.GetComponent<PropertyComponent>(entity);
        auto transform = coordinator.GetComponent<TransformComponent>(entity);

        if (!property->HasProperty(PropertyType::Health)) continue;

        float currentHealth = property->GetCurrentValue(PropertyType::Health);
        float maxHealth = property->GetMaxValue(PropertyType::Health);

        float healthPercent = currentHealth / maxHealth;
        if (healthPercent <= 0.0f) continue;

        PointF worldPos = transform->position;
        worldPos.y -= 20.0f; // 血条在敌人上方

        PointF screenPos = camera->WorldToScreen(worldPos);

        float healthBarWidth = 60.0f;
        float barLeft = screenPos.x - healthBarWidth / 2;
        float barTop = screenPos.y - healthBarHeight / 2;

        context->FillRectangle(RectF(barLeft - healthBarPadding, barTop - healthBarPadding,
                                     barLeft + healthBarWidth + healthBarPadding, barTop + healthBarHeight + healthBarPadding),
                              ColorF::FromRGB(0, 0, 0));

        context->FillRectangle(RectF(barLeft, barTop, barLeft + healthBarWidth * healthPercent, barTop + healthBarHeight),
                              ColorF::FromRGB(255, 0, 0));
    }
}

void GameRenderPass::RenderBossHealthBars(WinRTGraphicsContext* context, const std::shared_ptr<CameraComponent>& camera) {
    auto& coordinator = ECS::GetCoordinator();
    auto bossEntities = coordinator.GetEntitiesWithComponents<PropertyComponent, BossComponent, TransformComponent>();

    for (auto entity : bossEntities) {
        auto property = coordinator.GetComponent<PropertyComponent>(entity);
        auto transform = coordinator.GetComponent<TransformComponent>(entity);

        if (!property->HasProperty(PropertyType::Health)) continue;

        float currentHealth = property->GetCurrentValue(PropertyType::Health);
        float maxHealth = property->GetMaxValue(PropertyType::Health);

        float healthPercent = currentHealth / maxHealth;
        if (healthPercent <= 0.0f) continue;

        PointF worldPos = transform->position;
        worldPos.y -= 40.0f; // 血条在Boss上方

        PointF screenPos = camera->WorldToScreen(worldPos);

        float healthBarWidth = 150.0f;
        float barLeft = screenPos.x - healthBarWidth / 2;
        float barTop = screenPos.y - bossHealthBarHeight / 2;

        context->FillRectangle(RectF(barLeft - bossHealthBarPadding, barTop - bossHealthBarPadding,
                                     barLeft + healthBarWidth + bossHealthBarPadding, barTop + bossHealthBarHeight + bossHealthBarPadding),
                              ColorF::FromRGB(0, 0, 0));

        context->FillRectangle(RectF(barLeft, barTop, barLeft + healthBarWidth * healthPercent, barTop + bossHealthBarHeight),
                              ColorF::FromRGB(255, 165, 0)); // Boss血条使用橙色
    }
}

// ===== 特效（原 EffectView） =====

void GameRenderPass::RenderExplosions(WinRTGraphicsContext* context) {
    auto& coordinator = ECS::GetCoordinator();
    auto entities = coordinator.GetEntitiesWithComponents<ExplosionComponent, TransformComponent>();
    for (auto entity : entities) {
        auto explosion = coordinator.GetComponent<ExplosionComponent>(entity);
        auto transform = coordinator.GetComponent<TransformComponent>(entity);

        if (!explosion || !transform) continue;
        if (explosion->duration <= 0.0f) continue;

        float progress = 1.0f - (explosion->duration / explosion->maxDuration);
        float currentSize = explosion->currentSize + explosion->growthRate * progress;

        context->FillCircle(transform->position, currentSize, ColorF(1.0f, 0.647f, 0.0f, 1.0f - progress));
        context->DrawCircle(transform->position, currentSize, ColorF(1.0f, 1.0f, 1.0f, 1.0f - progress), 2.0f);
    }
}

void GameRenderPass::RenderParticleEffects(WinRTGraphicsContext* context) {
    auto& coordinator = ECS::GetCoordinator();
    auto entities = coordinator.GetEntitiesWithComponents<ParticleEffectComponent, TransformComponent>();
    for (auto entity : entities) {
        auto particleEffect = coordinator.GetComponent<ParticleEffectComponent>(entity);
        auto transform = coordinator.GetComponent<TransformComponent>(entity);

        if (!particleEffect || !transform) continue;
        if (!particleEffect->isActive) continue;

        for (const auto& particle : particleEffect->particles) {
            if (particle.lifetime <= 0.0f) continue;

            PointF pos = transform->position;
            pos.x += particle.position.x;
            pos.y += particle.position.y;

            ColorF color = particle.color;
            color.a = particle.alpha;

            context->FillCircle(pos, particle.size, color);
        }
    }
}

void GameRenderPass::RenderFlashEffects(WinRTGraphicsContext* context) {
    auto& coordinator = ECS::GetCoordinator();
    auto entities = coordinator.GetEntitiesWithComponents<FlashEffectComponent, TransformComponent>();
    for (auto entity : entities) {
        auto flashEffect = coordinator.GetComponent<FlashEffectComponent>(entity);
        auto transform = coordinator.GetComponent<TransformComponent>(entity);

        if (!flashEffect || !transform) continue;
        if (!flashEffect->isActive) continue;

        ColorF color = flashEffect->color;
        color.a = flashEffect->intensity;

        context->FillCircle(transform->position, flashEffect->size * flashEffect->intensity, color);
    }
}
