module;

#include "../../pch.h"

export module StarSurvivor.Systems.Story.Dialogue;

import <string>;
import <vector>;
import <functional>;

export struct Dialogue {
    std::string characterName;        // 角色名
    std::string characterId;          // 角色ID
    std::string text;                 // 对话文本
    std::string expression;           // 表情（对应图片资源）
    std::string background;           // 背景图资源名
    std::vector<std::string> choices; // 选项文本（如果有）
    std::function<bool()> condition = nullptr;
    std::function<void(int)> onChoiceSelected = nullptr;
    std::function<void()> onDialogueShown = nullptr;
};