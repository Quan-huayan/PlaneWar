export module GameFramework.Components.SpriteComponent;

import std;

import Utils;
import Framework;
import Utils;
import Framework.ResourceManifest;

export class SpriteComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "sprite"; }
    // 颜色解析："r,g,b" / "[r,g,b]" / "#RRGGBB"；失败回退白色
    static std::vector<std::string> SplitParts(const std::string& s, char sep) {
        std::vector<std::string> parts;
        std::string cur;
        for (char c : s) {
            if (c == sep) { parts.push_back(cur); cur.clear(); }
            else cur += c;
        }
        parts.push_back(cur);
        return parts;
    }
    static ColorF ParseColor(const std::string& raw) {
        float r = 255, g = 255, b = 255;
        std::string s = raw;
        if (!s.empty() && s.front() == '[' && s.back() == ']') s = s.substr(1, s.size() - 2);
        if (!s.empty() && s[0] == '#') {
            auto hex = [&](size_t off) { return (float)std::strtol(s.substr(off, 2).c_str(), nullptr, 16); };
            if (s.size() >= 7) return ColorF::FromRGB(hex(1), hex(3), hex(5));
            return ColorF::FromRGB(255, 255, 255);
        }
        auto parts = SplitParts(s, ',');
        if (parts.size() >= 3) {
            r = (float)std::atof(parts[0].c_str());
            g = (float)std::atof(parts[1].c_str());
            b = (float)std::atof(parts[2].c_str());
        }
        return ColorF::FromRGB(r, g, b);
    }
    void Serialize(Json::JsonValue& out) const override {
        out.Set("sprite", Json::JsonValue::MakeString(!assetName.empty() ? assetName : std::to_string(assetId)));
        if (customColor) {
            auto c = Json::JsonValue::MakeObject();
            c.Set("r", Json::JsonValue::MakeNumber(customColor->r));
            c.Set("g", Json::JsonValue::MakeNumber(customColor->g));
            c.Set("b", Json::JsonValue::MakeNumber(customColor->b));
            c.Set("a", Json::JsonValue::MakeNumber(customColor->a));
            out.Set("color", std::move(c));
        }
        out.Set("width", Json::JsonValue::MakeNumber(size.width));
        out.Set("height", Json::JsonValue::MakeNumber(size.height));
        out.Set("renderOrder", Json::JsonValue::MakeNumber(renderOrder));
        out.Set("visible", Json::JsonValue::MakeBool(visible));
    }
    void Deserialize(const Json::JsonValue& in) override {
        auto& sprite = in.Get("sprite");
        if (sprite.IsString() && !sprite.AsString().empty()) SetAsset(sprite.AsString());
        auto& color = in.Get("color");
        if (color.IsString()) SetColor(ParseColor(color.AsString()));
        else if (color.IsObject()) {
            SetColor(ColorF::FromRGB(
                (float)color.Get("r").AsNumber(), (float)color.Get("g").AsNumber(), (float)color.Get("b").AsNumber()));
        }
        if (in.Get("width").IsNumber() || in.Get("height").IsNumber()) {
            SetSize((float)in.Get("width").AsNumber(), (float)in.Get("height").AsNumber());
        }
        if (in.Get("renderOrder").IsNumber()) SetRenderOrder((int)in.Get("renderOrder").AsNumber());
        if (in.Get("visible").IsBool()) SetVisible(in.Get("visible").AsBool());
    }
    void SetAsset(const std::string& name) { assetName = name,LoadAsset(),dirty = true;}
    // 按资产 ID（FNV-1a hash）加载：路径经 ResourceManifest 运行时解析
    void SetAsset(AssetId id) { assetId = id, LoadAssetById(), dirty = true; }
    void SetAsset(std::shared_ptr<Resource> a) { resource = std::move(a), dirty = true; }
    SizeF GetSize() { return size; }
    void SetSize(float width, float height) 
        { size.width = width,size.height = height,dirty = true;}
    void SetColor(const ColorF& color);
    void ClearColor() { if (customColor) { customColor.reset(); dirty = true; } }
    bool HasCustomColor() const { return customColor != nullptr; }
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
    // 统一加载：manifest（字符串名经 FNV hash，与 AssetIds 同键）→ 路径
    // → 查缓存（键 = path）→ miss 则同步加载（每种贴图首次使用加载一次，之后命中）
    void LoadFromManifestPath(const std::string& path) {
        if (path.empty()) return;
        auto& manager = ResourceManager::GetInstance();
        resource = manager.GetResource(path);
        if (!resource || !resource->IsLoaded()) {
            resource = manager.LoadResource<BitmapResource>(path, path);
        }
        dirty = true;
    }

    void LoadAsset() {
        if (!assetName.empty()) {
            LoadFromManifestPath(Framework::ResourceManifest::GetInstance().GetResourcePath(HashFnv1a(assetName.c_str())));
        }
    }

    void LoadAssetById() {
        if (assetId != 0) {
            LoadFromManifestPath(Framework::ResourceManifest::GetInstance().GetResourcePath(assetId));
        }
    }

    std::string assetName;
    AssetId assetId = 0;
    std::shared_ptr<Resource> resource;
    std::unique_ptr<ColorF> customColor;
    SizeF size = {50,50};
    bool visible = true;
    int renderOrder = 0;
    bool dirty = true;
};
