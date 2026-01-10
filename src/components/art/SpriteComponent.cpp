module StarSurvivor.Components.SpriteComponent;

import <memory>;
import <string>;
import Utils;
import Framework;

// Definitions for SpriteComponent

void SpriteComponent::SetColor(const ColorF& color) {
    customColor = std::make_unique<ColorF>(color.r, color.g, color.b, color.a);
    if (!resource || (resource && resource->GetType() == ResourceType::Color)) {
        auto colorResource = std::make_shared<ColorResource>(color, "Color_" + color.ToHex());
        SetAsset(colorResource);
    }
    dirty = true;
}

void SpriteComponent::SetTexture(const std::wstring& path) {
    std::string pathStr(path.begin(), path.end());
    auto& manager = ResourceManager::GetInstance();
    auto loadedResource = manager.LoadResource(pathStr, ResourceType::Bitmap, "Texture_" + pathStr);
    if (loadedResource) SetAsset(loadedResource);
}

void SpriteComponent::Render(WinRTGraphicsContext* context, const RectF& destRect, float opacity) {
    if (!visible || !context) return;
    if (resource && resource->IsLoaded()) {
        if (auto artResource = std::dynamic_pointer_cast<ArtResource>(resource)) {
            artResource->Render(context, destRect, opacity);
        }
    } else if (customColor) 
        context->FillRectangle(destRect, ColorF(customColor->r, customColor->g, customColor->b, customColor->a * opacity));
}

void SpriteComponent::Render(WinRTGraphicsContext* context, const RectF& destRect, const RectF& sourceRect, float opacity) {
    if (!visible || !context) return;
    if (resource && resource->IsLoaded()) {
        if (auto artResource = std::dynamic_pointer_cast<ArtResource>(resource)) {
            artResource->Render(context, destRect, sourceRect, opacity);
        }
    } else {
        Render(context, destRect, opacity);
    }
}
