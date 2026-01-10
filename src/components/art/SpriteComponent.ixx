export module StarSurvivor.Components.SpriteComponent;

import <string>;
import <memory>;
import <sstream>;
import Utils;
import Framework;

export class SpriteComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "sprite"; }
    void Serialize(std::stringstream& ss) const override {
        ss << assetName << " " << size.width << " " << size.height;
        if (customColor) {
            ss << " " << customColor->r << " " << customColor->g << " " << customColor->b << " " << customColor->a;
        }
    }
    void Deserialize(std::stringstream& ss) override 
        { ss >> assetName >> size.width >> size.height,LoadAsset();}
    void SetAsset(const std::string& name) { assetName = name,LoadAsset(),dirty = true;}
    void SetAsset(std::shared_ptr<Resource> a) { resource = std::move(a), dirty = true; }
    SizeF GetSize() { return size; }
    void SetSize(float width, float height) 
        { size.width = width,size.height = height,dirty = true;}
    void SetColor(const ColorF& color);
    void SetTexture(const std::wstring& path);
    bool IsVisible() const { return visible; }
    void SetVisible(bool v) { if (visible != v) { visible = v; dirty = true; } }
    int GetRenderOrder() const { return renderOrder; }
    void SetRenderOrder(int order) 
        { renderOrder != order ? renderOrder = order, dirty = true : false; }
    bool IsDirty() const { return dirty; }
    void ClearDirty() { dirty = false; }

    // 渲染方法 (kept as declarations for module)
    void Render(WinRTGraphicsContext* context, const RectF& destRect, float opacity = 1.0f);
    void Render(WinRTGraphicsContext* context, const RectF& destRect, const RectF& sourceRect, float opacity = 1.0f);

    std::shared_ptr<Resource> GetResource() const { return resource; }

private:
    void LoadAsset() {
        if (!assetName.empty()) {
            auto& manager = ResourceManager::GetInstance();
            resource = manager.GetResource(assetName);
        }
    }

    std::string assetName;
    std::shared_ptr<Resource> resource;
    std::unique_ptr<ColorF> customColor;
    SizeF size = {50,50};
    bool visible = true;
    int renderOrder = 0;
    bool dirty = true;
};
