// utils/UIExtensions.ixx

module;

#include "pch.h"

export module UIExtensions;

import <string>;
import <sstream>;
import <vector>;
import <algorithm>;
import Utils;

// UI 工具类
export namespace UIExtensions {
    // 坐标转换相关方法
    namespace Coordinates {
        // 屏幕坐标转 UI 坐标
        export PointF ScreenToUIPoint(float screenX, float screenY, float screenWidth, float screenHeight) {
            return PointF(screenX, screenHeight - screenY);
        }
        
        // UI 坐标转屏幕坐标
        export PointF UIToScreenPoint(float uiX, float uiY, float screenWidth, float screenHeight) {
            return PointF(uiX, screenHeight - uiY);
        }
        
        // 相对坐标转绝对坐标
        export PointF RelativeToAbsolute(float relativeX, float relativeY, float containerWidth, float containerHeight) {
            return PointF(relativeX * containerWidth, relativeY * containerHeight);
        }
        
        // 绝对坐标转相对坐标
        export PointF AbsoluteToRelative(float absoluteX, float absoluteY, float containerWidth, float containerHeight) {
            return PointF(absoluteX / containerWidth, absoluteY / containerHeight);
        }
    }
    
    // 布局辅助方法
    namespace Layout {
        // 居中布局
        export RectF CalculateCenteredRect(float width, float height, float containerWidth, float containerHeight) {
            float x = (containerWidth - width) / 2.0f;
            float y = (containerHeight - height) / 2.0f;
            return RectF(x, y, x + width, y + height);
        }
        
        // 水平布局
        export std::vector<RectF> CalculateHorizontalLayout(const std::vector<float>& widths, float height, float spacing, float containerWidth, float containerHeight, float padding = 0.0f) {
            std::vector<RectF> rects;
            float totalWidth = padding * 2.0f;
            
            for (float w : widths) {
                totalWidth += w + spacing;
            }
            totalWidth -= spacing; // 减去最后一个间距
            
            float startX = (containerWidth - totalWidth) / 2.0f + padding;
            float y = (containerHeight - height) / 2.0f;
            
            for (float w : widths) {
                rects.emplace_back(startX, y, startX + w, y + height);
                startX += w + spacing;
            }
            
            return rects;
        }
        
        // 垂直布局
        export std::vector<RectF> CalculateVerticalLayout(const std::vector<float>& heights, float width, float spacing, float containerWidth, float containerHeight, float padding = 0.0f) {
            std::vector<RectF> rects;
            float totalHeight = padding * 2.0f;
            
            for (float h : heights) {
                totalHeight += h + spacing;
            }
            totalHeight -= spacing; // 减去最后一个间距
            
            float x = (containerWidth - width) / 2.0f;
            float startY = (containerHeight - totalHeight) / 2.0f + padding;
            
            for (float h : heights) {
                rects.emplace_back(x, startY, x + width, startY + h);
                startY += h + spacing;
            }
            
            return rects;
        }
        
        // 网格布局
        export std::vector<RectF> CalculateGridLayout(int rows, int cols, float itemWidth, float itemHeight, float spacingX, float spacingY, float containerWidth, float containerHeight, float padding = 0.0f) {
            std::vector<RectF> rects;
            
            float totalWidth = padding * 2.0f + cols * itemWidth + (cols - 1) * spacingX;
            float totalHeight = padding * 2.0f + rows * itemHeight + (rows - 1) * spacingY;
            
            float startX = (containerWidth - totalWidth) / 2.0f + padding;
            float startY = (containerHeight - totalHeight) / 2.0f + padding;
            
            for (int row = 0; row < rows; row++) {
                for (int col = 0; col < cols; col++) {
                    float x = startX + col * (itemWidth + spacingX);
                    float y = startY + row * (itemHeight + spacingY);
                    rects.emplace_back(x, y, x + itemWidth, y + itemHeight);
                }
            }
            
            return rects;
        }
    }
    
    // 颜色处理方法
    namespace Color {
        // 线性插值颜色
        export ColorF Lerp(const ColorF& from, const ColorF& to, float t) {
            t = std::clamp(t, 0.0f, 1.0f);
            return ColorF(
                from.r + (to.r - from.r) * t,
                from.g + (to.g - from.g) * t,
                from.b + (to.b - from.b) * t,
                from.a + (to.a - from.a) * t
            );
        }
        
        // 生成渐变颜色
        export std::vector<ColorF> GenerateGradient(const ColorF& startColor, const ColorF& endColor, int steps) {
            std::vector<ColorF> colors;
            for (int i = 0; i < steps; i++) {
                float t = static_cast<float>(i) / (steps - 1);
                colors.push_back(Lerp(startColor, endColor, t));
            }
            return colors;
        }
        
        // 调整颜色亮度
        export ColorF AdjustBrightness(const ColorF& color, float factor) {
            return ColorF(
                std::clamp(color.r * factor, 0.0f, 1.0f),
                std::clamp(color.g * factor, 0.0f, 1.0f),
                std::clamp(color.b * factor, 0.0f, 1.0f),
                color.a
            );
        }
        
        // 调整颜色饱和度
        export ColorF AdjustSaturation(const ColorF& color, float factor) {
            float gray = 0.299f * color.r + 0.587f * color.g + 0.114f * color.b;
            return ColorF(
                gray + (color.r - gray) * factor,
                gray + (color.g - gray) * factor,
                gray + (color.b - gray) * factor,
                color.a
            );
        }
    }
    
    // 文本处理方法
    namespace Text {
        // 格式化数字（添加千位分隔符）
        export std::string FormatNumber(int number) {
            std::stringstream ss;
            ss.imbue(std::locale(""));
            ss << number;
            return ss.str();
        }
        
        // 格式化浮点数（指定小数位数）
        export std::string FormatFloat(float value, int decimalPlaces = 2) {
            std::stringstream ss;
            ss.precision(decimalPlaces);
            ss << std::fixed << value;
            return ss.str();
        }
        
        // 截断文本（如果过长）
        export std::string TruncateText(const std::string& text, int maxLength, const std::string& suffix = "...") {
            if (text.length() <= maxLength) {
                return text;
            }
            return text.substr(0, maxLength - suffix.length()) + suffix;
        }
        
        // 分割文本为多行
        export std::vector<std::string> SplitTextIntoLines(const std::string& text, int maxLineLength) {
            std::vector<std::string> lines;
            std::string currentLine;
            
            for (char c : text) {
                if (c == '\n') {
                    lines.push_back(currentLine);
                    currentLine.clear();
                } else {
                    if (currentLine.length() >= maxLineLength) {
                        lines.push_back(currentLine);
                        currentLine.clear();
                    }
                    currentLine += c;
                }
            }
            
            if (!currentLine.empty()) {
                lines.push_back(currentLine);
            }
            
            return lines;
        }
    }
    
    // UI 动画辅助方法
    namespace Animation {
        // 缓动函数
        export float EaseInOut(float t) {
            return t < 0.5f ? 4 * t * t * t : 1 - pow(-2 * t + 2, 3) / 2;
        }
        
        export float EaseIn(float t) {
            return t * t;
        }
        
        export float EaseOut(float t) {
            return 1 - pow(1 - t, 2);
        }
        
        // 线性插值
        export float Lerp(float from, float to, float t) {
            return from + (to - from) * t;
        }
        
        // 向量插值
        export PointF Lerp(const PointF& from, const PointF& to, float t) {
            return PointF(
                from.x + (to.x - from.x) * t,
                from.y + (to.y - from.y) * t
            );
        }
        
        // 矩形插值
        export RectF Lerp(const RectF& from, const RectF& to, float t) {
            return RectF(
                Lerp(from.left, to.left, t),
                Lerp(from.top, to.top, t),
                Lerp(from.right, to.right, t),
                Lerp(from.bottom, to.bottom, t)
            );
        }
    }
    
    // 响应式布局辅助方法
    namespace Responsive {
        // 根据屏幕尺寸计算元素大小
        export SizeF CalculateResponsiveSize(float relativeWidth, float relativeHeight, float screenWidth, float screenHeight) {
            return SizeF(
                screenWidth * relativeWidth,
                screenHeight * relativeHeight
            );
        }
        
        // 根据屏幕尺寸计算字体大小
        export float CalculateResponsiveFontSize(float baseSize, float screenWidth, float screenHeight) {
            float diagonal = std::sqrt(screenWidth * screenWidth + screenHeight * screenHeight);
            float baseDiagonal = std::sqrt(1920.0f * 1920.0f + 1080.0f * 1080.0f); // 1080p 基准
            return baseSize * (diagonal / baseDiagonal);
        }
        
        // 检查是否为移动设备尺寸
        export bool IsMobileSize(float screenWidth, float screenHeight) {
            float minDimension = std::min(screenWidth, screenHeight);
            return minDimension < 768.0f;
        }
        
        // 检查是否为平板尺寸
        export bool IsTabletSize(float screenWidth, float screenHeight) {
            float minDimension = std::min(screenWidth, screenHeight);
            return minDimension >= 768.0f && minDimension < 1024.0f;
        }
        
        // 检查是否为桌面尺寸
        export bool IsDesktopSize(float screenWidth, float screenHeight) {
            float minDimension = std::min(screenWidth, screenHeight);
            return minDimension >= 1024.0f;
        }
    }
}
