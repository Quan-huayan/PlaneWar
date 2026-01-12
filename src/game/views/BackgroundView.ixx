// BackgroundView.ixx
export module StarSurvivor.Game.Views.BackgroundView;

import <random>;
import Framework;
import StarSurvivor.Events;
import StarSurvivor.Game.Views.BaseView;

struct Star {
    float x, y, brightness;
};

// 背景视图
export class BackgroundView : public BaseView {
public:
    void Initialize() {
        // 初始大小设置
        SetSize({800.0f, 600.0f});
        InitializeStars(15000);
        ECS::GetCoordinator().GetEventManager().Subscribe<RenderPrepareEvent>(
            [this](ECS::EntityID entityID, std::shared_ptr<RenderPrepareEvent> event)
            {
                this->RenderPrepare(event->context);
            }
        );
    }
    
    void Render(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) override {
        ShowBackground(context, coordinator);
        BaseView::Render(context, coordinator);
    }
    
    void RenderPrepare(WinRTGraphicsContext* context) {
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
    
    void Resize(int width, int height) override {
        SetPosition({0.0f, 0.0f});
        SetSize({(float)width, (float)height});
        
        // 重新初始化星星以适应新窗口大小
        InitializeStars(15000);
    }
    
private:
    void InitializeStars(int starCount) {
        isStarReady = false;
        stars.clear();
        stars.reserve(starCount);
        
        float windowWidth = GetSize().width;
        float windowHeight = GetSize().height;
        
        if(windowWidth < 400) windowWidth = 400;
        if(windowHeight < 300) windowHeight = 300; 
        
        // 使用随机设备初始化随机数生成器
        std::random_device rd;
        rng.seed(rd());
        
        // 1. 生成银河中心区域（密集、明亮的核心）: 15%
        int count = starCount * 15 / 100;
        {
            float centerX = windowWidth * (0.25f + 0.02f * std::sin(rng() % 1000 / 1000.0f));  // 稍微偏移中心
            float centerY = windowHeight * (0.35f + 0.02f * std::cos(rng() % 1000 / 1000.0f));
            
            std::normal_distribution<float> distRadius(0.0f, std::min(windowWidth, windowHeight) * 0.15f);
            std::uniform_real_distribution<float> distAngle(0.0f, 2.0f * 3.1415926f);
            std::exponential_distribution<float> distBrightness(2.0f);  // 指数分布，更多暗星
            
            for (int i = 0; i < count; ++i) {
                float radius = std::abs(distRadius(rng)) * (0.2f + 0.8f * (rng() % 1000) / 1000.0f);
                float angle = distAngle(rng);
                
                float x = centerX + radius * std::cos(angle);
                float y = centerY + radius * std::sin(angle);
                
                if (x < 0 || x >= windowWidth || y < 0 || y >= windowHeight) {
                    continue;
                }
                
                // 银河中心更亮
                float brightness = 0.2f + 0.8f * distBrightness(rng);
                brightness *= std::exp(-radius / (std::min(windowWidth, windowHeight) * 0.1f));  // 离中心越远越暗
                brightness = std::clamp(brightness, 0.3f, 1.0f);
                
                stars.push_back({x, y, brightness});
            }
        }
        
        // 2. 生成银河旋臂: 30%
        count = starCount * 30 / 100;
        {
            float centerX = windowWidth * 0.25f;
            float centerY = windowHeight * 0.35f;
            float maxRadius = std::min(windowWidth, windowHeight) * 0.45f;
            
            // 使用多个旋臂
            constexpr int armCount = 6;
            std::uniform_int_distribution<int> distArm(0, armCount - 1);
            
            for (int i = 0; i < count; ++i) {
                int armIndex = distArm(rng);
                float armOffset = (armIndex * 2.0f * 3.1415926f) / armCount;
                
                // 螺旋参数 - 更紧密的螺旋
                float t = std::uniform_real_distribution<float>(0.0f, 1.0f)(rng);
                float radius = maxRadius * (0.1f + 0.9f * t * t);  // 非线性，更多在外围
                
                // 螺旋角度方程
                float angle = armOffset + 3.0f * std::log(1.0f + radius / (maxRadius * 0.1f));
                
                // 添加一些随机偏移
                std::normal_distribution<float> distRadialOffset(0.0f, maxRadius * 0.02f);
                std::normal_distribution<float> distAngularOffset(0.0f, 0.2f);
                
                radius += distRadialOffset(rng);
                angle += distAngularOffset(rng);
                
                float x = centerX + radius * std::cos(angle);
                float y = centerY + radius * std::sin(angle);
                
                if (x < 0 || x >= windowWidth || y < 0 || y >= windowHeight) {
                    continue;
                }
                
                // 旋臂上的星星亮度变化
                float brightness = 0.1f + 0.9f * std::uniform_real_distribution<float>(0.0f, 1.0f)(rng);
                brightness *= 0.7f + 0.3f * std::sin(angle * 3.0f);  // 旋臂上有明暗变化
                brightness = std::clamp(brightness, 0.1f, 1.0f);
                
                stars.push_back({x, y, brightness});
            }
        }
        
        // 3. 生成随机背景星星: 40%
        count = starCount * 40 / 100;
        {
            std::uniform_real_distribution<float> distX(0.0f, windowWidth);
            std::uniform_real_distribution<float> distY(0.0f, windowHeight);
            
            // 使用指数分布生成更多暗星，少量亮星
            std::exponential_distribution<float> distBrightness(3.0f);
            
            for (int i = 0; i < count; ++i) {
                float x = distX(rng);
                float y = distY(rng);
                
                // 检查是否在银河区域内，如果在则跳过（避免重复）
                float dx = x - windowWidth * 0.25f;
                float dy = y - windowHeight * 0.35f;
                float distFromCenter = std::hypot(dx, dy);
                
                // 如果在银河区域，降低亮度或跳过
                if (distFromCenter < std::min(windowWidth, windowHeight) * 0.3f) {
                    // 银河区域内，星星较少且较暗
                    if ((rng() % 100) < 70) {  // 70%概率跳过
                        continue;
                    }
                }
                
                float brightness = distBrightness(rng);
                brightness = std::clamp(brightness, 0.05f, 1.0f);
                
                stars.push_back({x, y, brightness});
            }
        }
        
        // 4. 生成星团（疏散星团、球状星团）: 15%
        count = starCount * 15 / 100;
        {
            int numClusters = 8 + (rng() % 8);  // 8-15个星团
            
            for (int clusterIdx = 0; clusterIdx < numClusters; ++clusterIdx) {
                // 星团中心位置（避免在银河中心附近）
                float centerX, centerY;
                bool validPosition = false;
                
                for (int attempt = 0; attempt < 10 && !validPosition; ++attempt) {
                    centerX = std::uniform_real_distribution<float>(
                        windowWidth * 0.05f, windowWidth * 0.95f)(rng);
                    centerY = std::uniform_real_distribution<float>(
                        windowHeight * 0.05f, windowHeight * 0.95f)(rng);
                    
                    // 检查是否离银河中心太近
                    float dx = centerX - windowWidth * 0.25f;
                    float dy = centerY - windowHeight * 0.35f;
                    float dist = std::hypot(dx, dy);
                    
                    if (dist > std::min(windowWidth, windowHeight) * 0.35f) {
                        validPosition = true;
                    }
                }
                
                if (!validPosition) continue;
                
                // 星团大小和星星数量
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
                    
                    // 星团中心更亮
                    float brightness = distClusterBrightness(rng) * std::exp(-normalizedDist * 2.0f);
                    brightness = std::clamp(brightness, 0.1f, 1.0f);
                    
                    stars.push_back({x, y, brightness});
                }
            }
        }
        
        // 5. 添加一些特别亮的星星（恒星、超新星遗迹等）: 额外添加，不超过总数
        {
            int brightStarCount = std::min(20, starCount / 50);
            
            std::uniform_real_distribution<float> distX(0.0f, windowWidth);
            std::uniform_real_distribution<float> distY(0.0f, windowHeight);
            
            for (int i = 0; i < brightStarCount; ++i) {
                float x = distX(rng);
                float y = distY(rng);
                
                // 确保不在银河中心附近（避免太密集）
                float dx = x - windowWidth * 0.25f;
                float dy = y - windowHeight * 0.35f;
                float dist = std::hypot(dx, dy);
                
                if (dist < std::min(windowWidth, windowHeight) * 0.2f) {
                    continue;
                }
                
                // 非常亮的星星
                float brightness = 0.8f + 0.2f * (rng() % 1000) / 1000.0f;
                
                stars.push_back({x, y, brightness});
            }
        }
        
        // 按亮度排序，亮星在后渲染（覆盖暗星）
        std::sort(stars.begin(), stars.end(), 
            [](const Star& a, const Star& b) { 
                return a.brightness < b.brightness;  // 暗星先渲染
            });
    }
    
    void ShowBackground(WinRTGraphicsContext* context, ECS::Coordinator& coordinator) {
        float windowWidth = GetSize().width;
        float windowHeight = GetSize().height;
        
        context->FillRectangle(RectF(0, 0, windowWidth, windowHeight), ColorF(0.039f, 0.039f, 0.118f));
        if (!isStarReady)
        {
            for (const auto& p : stars) {
                context->FillRectangle(RectF(p.x, p.y, p.x + 1, p.y + 1), ColorF(1.0f, 1.0f, 1.0f));
            }
            coordinator.GetEventManager().Emit<RenderPrepareEvent>(0,context);
        }
        else context->DrawList(starListID);
    }
    
private:
    std::vector<Star> stars;
    bool isStarReady = false;
    int starListID = -1;
    std::mt19937_64 rng;
};

