// StorySystem.h
module;

#include "../../pch.h"

// 许多 GUI 计算需重写

export module StarSurvivor.Systems.StorySystem;

import <string>;
import <vector>;
import <memory>;
import <unordered_map>;
import <unordered_set>;
import <functional>;
import <random>;
import <algorithm>;
import Utils;
import Logger;
import Framework;

import StarSurvivor.Systems.UpgradeTypes;
import StarSurvivor.Game.Views.StoryView;

// 剧情对话结构
export struct Dialogue {
    std::string characterName;        // 角色名
    std::string characterId;          // 角色ID
    std::string text;                 // 对话文本
    std::string expression;           // 表情（对应图片资源）
    std::string background;           // 背景图资源名
    std::vector<std::string> choices; // 选项文本（如果有）
    
    // 条件判断函数（用于分支剧情）
    std::function<bool()> condition = nullptr;
    
    // 选择后处理函数
    std::function<void(int)> onChoiceSelected = nullptr;
    
    // 对话显示后处理
    std::function<void()> onDialogueShown = nullptr;
};

// 剧情节点
export class StoryNode {
public:
    StoryNode(const std::string& id) : id(id) {}
    
    void AddDialogue(const Dialogue& dialogue) {
        dialogues.push_back(dialogue);
    }
    
    void AddChoice(const std::string& choiceText, const std::string& nextNodeId) {
        choices.push_back({choiceText, nextNodeId});
    }
    
    bool HasChoices() const { return !choices.empty(); }
    bool IsEnd() const { return isEndNode; }
    
    std::string GetId() const { return id; }
    const std::vector<Dialogue>& GetDialogues() const { return dialogues; }
    const std::vector<std::pair<std::string, std::string>>& GetChoices() const { return choices; }
    
    void SetEndNode(bool end) { isEndNode = end; }
    void SetNextNode(const std::string& nextId) { nextNodeId = nextId; }
    std::string GetNextNode() const { return nextNodeId; }
    
private:
    std::string id;
    std::vector<Dialogue> dialogues;
    std::vector<std::pair<std::string, std::string>> choices; // <选项文本, 下一节点ID>
    std::string nextNodeId;
    bool isEndNode = false;
};

// 知识问答
export class KnowledgeQuestion {
public:
    struct Answer {
        std::string text;
        bool isCorrect;
        std::string explanation; // 答案解析
    };
    
    KnowledgeQuestion(const std::string& id, const std::string& question, 
                     const std::string& category)
        : id(id), question(question), category(category) {}
    
    void AddAnswer(const std::string& text, bool isCorrect, const std::string& explanation = "") {
        answers.push_back({text, isCorrect, explanation});
    }
    
    bool CheckAnswer(int answerIndex) const {
        if (answerIndex >= 0 && answerIndex < static_cast<int>(answers.size())) {
            return answers[answerIndex].isCorrect;
        }
        return false;
    }
    
    std::string GetId() const { return id; }
    std::string GetQuestion() const { return question; }
    std::string GetCategory() const { return category; }
    const std::vector<Answer>& GetAnswers() const { return answers; }
    int GetCorrectAnswerIndex() const {
        for (size_t i = 0; i < answers.size(); ++i) {
            if (answers[i].isCorrect) return static_cast<int>(i);
        }
        return -1;
    }
    
private:
    std::string id;
    std::string question;
    std::string category; // 问题类别（对应魔法体系）
    std::vector<Answer> answers;
};

// 魔法体系
export class MagicSystem {
public:
    enum class MagicType {
        Elemental,      // 元素魔法
        SpaceTime,      // 时空魔法
        LifeForce,      // 生命魔法
        Arcane,         // 奥术魔法
        Shadow,         // 暗影魔法
        Light           // 光明魔法
    };
    
    MagicSystem(MagicType type) : type(type) {
        level = 1;
        experience = 0;
        
        // 初始化名称和描述
        switch (type) {
        case MagicType::Elemental:
            name = "元素魔法";
            description = "掌控火、水、风、土等自然元素的力量";
            break;
        case MagicType::SpaceTime:
            name = "时空魔法";
            description = "操纵时间和空间的神秘法术";
            break;
        case MagicType::LifeForce:
            name = "生命魔法";
            description = "涉及生命、治愈和自然的力量";
            break;
        case MagicType::Arcane:
            name = "奥术魔法";
            description = "纯粹的魔法能量，最基础的魔法形式";
            break;
        case MagicType::Shadow:
            name = "暗影魔法";
            description = "来自阴影和黑暗位面的力量";
            break;
        case MagicType::Light:
            name = "光明魔法";
            description = "代表秩序、神圣和光明的力量";
            break;
        }
        
        // 每级需要的历练点
        experiencePerLevel = 100;
        
        // 初始化魔法效果
        InitializeEffects();
    }
    
    void AddExperience(int amount) {
        experience += amount;
        
        // 检查升级
        while (experience >= GetExperienceForNextLevel()) {
            LevelUp();
        }
    }
    
    void LevelUp() {
        level++;
        experience -= GetExperienceForNextLevel();
        
        // 增强魔法效果
        for (auto& effect : effects) {
            effect.second.value *= 1.2f; // 每级增强20%
        }
        
        if (onLevelUp) onLevelUp(level);
    }
    
    int GetExperienceForNextLevel() const {
        return experiencePerLevel * level;
    }
    
    float GetEffectValue(const std::string& effectName) const {
        auto it = effects.find(effectName);
        if (it != effects.end()) {
            return it->second.value;
        }
        return 0.0f;
    }
    
    void ApplyUpgradeEffect(UpgradeOption& upgrade) const {
        // 根据魔法类型和等级增强升级选项
        switch (type) {
        case MagicType::Elemental:
            if (upgrade.name.find("火") != std::string::npos ||
                upgrade.name.find("水") != std::string::npos ||
                upgrade.name.find("风") != std::string::npos ||
                upgrade.name.find("土") != std::string::npos) {
                upgrade.value *= (1.0f + level * 0.1f); // 每级增强10%
                upgrade.tier = std::min(upgrade.tier + 1, 5); // 提高品级
            }
            break;
            
        case MagicType::SpaceTime:
            if (upgrade.name.find("时间") != std::string::npos ||
                upgrade.name.find("空间") != std::string::npos ||
                upgrade.name.find("黑洞") != std::string::npos) {
                upgrade.value *= (1.0f + level * 0.15f);
                upgrade.tier = std::min(upgrade.tier + 1, 5);
            }
            break;
            
        case MagicType::LifeForce:
            if (upgrade.name.find("生命") != std::string::npos ||
                upgrade.name.find("治疗") != std::string::npos ||
                upgrade.name.find("护盾") != std::string::npos) {
                upgrade.value *= (1.0f + level * 0.12f);
                upgrade.tier = std::min(upgrade.tier + 1, 5);
            }
            break;
            
        case MagicType::Arcane:
            // 奥术魔法增强所有魔法类升级
            if (upgrade.name.find("魔法") != std::string::npos ||
                upgrade.name.find("能量") != std::string::npos) {
                upgrade.value *= (1.0f + level * 0.08f);
                upgrade.tier = std::min(upgrade.tier + 1, 5);
            }
            break;
            
        case MagicType::Shadow:
            if (upgrade.name.find("暗影") != std::string::npos ||
                upgrade.name.find("穿透") != std::string::npos ||
                upgrade.name.find("腐蚀") != std::string::npos) {
                upgrade.value *= (1.0f + level * 0.13f);
                upgrade.tier = std::min(upgrade.tier + 1, 5);
            }
            break;
            
        case MagicType::Light:
            if (upgrade.name.find("光明") != std::string::npos ||
                upgrade.name.find("神圣") != std::string::npos ||
                upgrade.name.find("净化") != std::string::npos) {
                upgrade.value *= (1.0f + level * 0.12f);
                upgrade.tier = std::min(upgrade.tier + 1, 5);
            }
            break;
        }
    }
    
    MagicType GetType() const { return type; }
    std::string GetName() const { return name; }
    std::string GetDescription() const { return description; }
    int GetLevel() const { return level; }
    int GetExperience() const { return experience; }
    
    std::function<void(int)> onLevelUp;
    
private:
    void InitializeEffects() {
        // 初始化每种魔法的效果
        switch (type) {
        case MagicType::Elemental:
            effects["fire_damage"] = {1.0f, "火焰伤害加成"};
            effects["water_slow"] = {1.0f, "水流减速效果"};
            effects["wind_speed"] = {1.0f, "疾风移动速度"};
            effects["earth_defense"] = {1.0f, "大地防御加成"};
            break;
            
        case MagicType::SpaceTime:
            effects["time_slow"] = {1.0f, "时间减缓效果"};
            effects["space_warp"] = {1.0f, "空间扭曲概率"};
            effects["blackhole_power"] = {1.0f, "黑洞威力"};
            break;
            
        case MagicType::LifeForce:
            effects["healing_power"] = {1.0f, "治疗效果"};
            effects["shield_strength"] = {1.0f, "护盾强度"};
            effects["life_drain"] = {1.0f, "生命汲取"};
            break;
            
        case MagicType::Arcane:
            effects["magic_power"] = {1.0f, "魔法威力"};
            effects["mana_efficiency"] = {1.0f, "魔力效率"};
            effects["spell_cooldown"] = {1.0f, "法术冷却"};
            break;
            
        case MagicType::Shadow:
            effects["shadow_damage"] = {1.0f, "暗影伤害"};
            effects["pierce_chance"] = {1.0f, "穿透概率"};
            effects["crit_damage"] = {1.0f, "暴击伤害"};
            break;
            
        case MagicType::Light:
            effects["light_damage"] = {1.0f, "光明伤害"};
            effects["purify_chance"] = {1.0f, "净化概率"};
            effects["blessing_power"] = {1.0f, "祝福效果"};
            break;
        }
    }
    
    struct MagicEffect {
        float value;
        std::string description;
    };
    
    MagicType type;
    std::string name;
    std::string description;
    int level;
    int experience;
    int experiencePerLevel;
    std::unordered_map<std::string, MagicEffect> effects;
};

// 剧情管理器
export class StoryManager {
public:
    static StoryManager& GetInstance() {
        static StoryManager instance;
        return instance;
    }
    
    void Initialize() {
        // 初始化所有魔法体系
        InitializeMagicSystems();
        
        // 初始化剧情
        InitializeStories();
        
        // 初始化知识问答
        InitializeQuestions();
        
        // 加载资源
        LoadStoryAssets();
        
        // 创建StoryView实例
        storyView = std::make_unique<StoryView>();
        
        currentState = State::Idle;
        currentDialogueIndex = 0;
        currentChoiceIndex = -1;
    }
    
    void UnlockStoryForLevel(int level) {
        // 根据关卡解锁对应的剧情
        Logger::GetInstance().Info("解锁关卡 " + std::to_string(level) + " 的剧情");
        
        // 这里可以根据关卡数解锁不同的剧情
        switch (level) {
        case 1:
            UnlockStory("intro_story");
            break;
        case 2:
            UnlockStory("mystery_encounter");
            break;
        case 3:
            UnlockStory("ancient_ruins");
            break;
        case 4:
            UnlockStory("alien_artifact");
            break;
        case 5:
            UnlockStory("final_battle");
            break;
        default:
            break;
        }
    }
    
    void UnlockStory(const std::string& storyId) {
        // 解锁指定剧情
        unlockedStories.insert(storyId);
        Logger::GetInstance().Info("解锁剧情: " + storyId);
    }
    
    bool IsStoryUnlocked(const std::string& storyId) const {
        return unlockedStories.find(storyId) != unlockedStories.end();
    }
    
    void StartMysteryStory() {
        if (currentState != State::Idle) return;
        
        // 随机选择一个可用的剧情
        std::vector<std::string> availableStories;
        for (const auto& story : stories) {
            // 检查是否满足触发条件
            if (CheckStoryCondition(story.first)) {
                availableStories.push_back(story.first);
            }
        }
        
        if (availableStories.empty()) {
            // 没有可用剧情，使用默认剧情
            currentStoryId = "intro_story";
        } else {
            // 随机选择
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_int_distribution<> dist(0, static_cast<int>(availableStories.size()) - 1);
            currentStoryId = availableStories[dist(gen)];
        }
        
        // 开始剧情
        currentState = State::InStory;
        currentStoryNode = stories[currentStoryId]->GetNextNode();
        currentDialogueIndex = 0;
        
        LoadCurrentStoryNode();
        
        // 暂停游戏
        if (onStoryStart) onStoryStart();
    }
    
    void StartKnowledgeTest(MagicSystem::MagicType magicType) {
        if (currentState != State::Idle) return;
        
        currentState = State::InKnowledgeTest;
        currentMagicType = magicType;
        currentQuestionIndex = 0;
        score = 0;
        totalQuestions = 3; // 每次测试3个问题
        
        // 获取该魔法类型的问题
        auto questions = GetQuestionsByMagicType(magicType);
        if (questions.empty()) return;
        
        // 随机选择问题
        testQuestions.clear();
        std::random_device rd;
        std::mt19937 gen(rd());
        
        // 确保不重复
        std::vector<KnowledgeQuestion*> availableQuestions = questions;
        for (int i = 0; i < totalQuestions && !availableQuestions.empty(); ++i) {
            std::uniform_int_distribution<> dist(0, static_cast<int>(availableQuestions.size()) - 1);
            int index = dist(gen);
            testQuestions.push_back(availableQuestions[index]);
            availableQuestions.erase(availableQuestions.begin() + index);
        }
        
        // 显示第一个问题
        ShowCurrentQuestion();
        
        if (onKnowledgeTestStart) onKnowledgeTestStart(magicType);
    }
    
    void Update(float deltaTime) {
        if (currentState == State::InStory) {
            // 更新StoryView
            if (storyView) {
                storyView->Update(deltaTime);
            }
            
            // 更新故事计时器（用于自动对话）
            if (autoAdvance && !currentChoices.empty()) {
                autoAdvanceTimer += deltaTime;
                if (autoAdvanceTimer >= autoAdvanceTime) {
                    NextDialogue();
                    autoAdvanceTimer = 0;
                }
            }
        }
    }
    
    void Render(WinRTGraphicsContext* context) {
        if (!context) return;
        
        switch (currentState) {
        case State::InStory:
            RenderStory(context);
            break;
            
        case State::InKnowledgeTest:
            RenderKnowledgeTest(context);
            break;
            
        case State::ShowingResult:
            RenderTestResult(context);
            break;
            
        default:
            break;
        }
    }
    
    void HandleInput(int mouseX, int mouseY, bool mouseDown) {
        if (currentState == State::InStory && storyView) {
            storyView->HandleInput(mouseX, mouseY, mouseDown);
        }
        
        if (!mouseDown) return;
        
        switch (currentState) {
        case State::InStory:
            HandleStoryInput(mouseX, mouseY);
            break;
            
        case State::InKnowledgeTest:
            HandleKnowledgeTestInput(mouseX, mouseY);
            break;
            
        case State::ShowingResult:
            if (resultContinueButton.Contains(mouseX, mouseY)) {
                EndKnowledgeTest();
            }
            break;
        default:
            break;
        }
    }
    
    void NextDialogue() {
        if (currentState != State::InStory) return;
        
        if (currentStoryNode.empty()) {
            // 没有当前节点，尝试获取下一个
            if (!currentStoryId.empty()) {
                auto story = stories[currentStoryId].get();
                currentStoryNode = story->GetNextNode();
                currentDialogueIndex = 0;
                LoadCurrentStoryNode();
            } else {
                EndStory();
            }
            return;
        }
        
        auto nodeIt = storyNodes.find(currentStoryNode);
        if (nodeIt == storyNodes.end()) {
            EndStory();
            return;
        }
        
        StoryNode* node = nodeIt->second.get();
        
        if (currentDialogueIndex < node->GetDialogues().size() - 1) {
            // 还有更多对话
            currentDialogueIndex++;
        } else {
            // 当前节点对话结束
            if (node->HasChoices()) {
                // 等待玩家选择
                currentChoices = node->GetChoices();
                currentChoiceIndex = -1;
            } else if (!node->GetNextNode().empty()) {
                // 前往下一个节点
                currentStoryNode = node->GetNextNode();
                currentDialogueIndex = 0;
                LoadCurrentStoryNode();
            } else if (node->IsEnd()) {
                // 故事结束
                EndStory();
            } else {
                // 默认结束
                EndStory();
            }
        }
    }
    
    void SelectChoice(int choiceIndex) {
        if (currentState != State::InStory || currentChoices.empty()) return;
        
        if (choiceIndex >= 0 && choiceIndex < static_cast<int>(currentChoices.size())) {
            currentChoiceIndex = choiceIndex;
            
            // 执行选择后处理
            auto nodeIt = storyNodes.find(currentStoryNode);
            if (nodeIt != storyNodes.end()) {
                StoryNode* node = nodeIt->second.get();
                if (node->GetDialogues().size() > currentDialogueIndex) {
                    Dialogue& dialogue = const_cast<Dialogue&>(node->GetDialogues()[currentDialogueIndex]);
                    if (dialogue.onChoiceSelected) {
                        dialogue.onChoiceSelected(choiceIndex);
                    }
                }
            }
            
            // 前往选择的节点
            std::string nextNodeId = currentChoices[choiceIndex].second;
            if (!nextNodeId.empty()) {
                currentStoryNode = nextNodeId;
                currentDialogueIndex = 0;
                currentChoices.clear();
                LoadCurrentStoryNode();
            } else {
                EndStory();
            }
        }
    }
    
    void AnswerQuestion(int answerIndex) {
        if (currentState != State::InKnowledgeTest || currentQuestionIndex >= testQuestions.size()) return;
        
        KnowledgeQuestion* question = testQuestions[currentQuestionIndex];
        if (!question) return;
        
        bool correct = question->CheckAnswer(answerIndex);
        if (correct) {
            score++;
        }
        
        // 显示正确答案和解释
        ShowAnswerFeedback(question, answerIndex);
        
        // 延迟后进入下一个问题
        feedbackTimer = 2.0f; // 显示2秒反馈
        showFeedback = true;
    }
    
    void EndStory() {
        if (currentState != State::InStory) return;
        
        // 故事结束后，根据结果给予奖励或进入知识问答
        if (currentStoryId == "intro_story" || currentStoryId == "mystery_encounter") {
            // 进入知识问答
            StartKnowledgeTest(GetRandomMagicType());
        } else {
            // 直接给予奖励
            GiveStoryReward();
        }
        
        currentState = State::Idle;
        if (onStoryEnd) onStoryEnd();
    }
    
    void EndKnowledgeTest() {
        if (currentState != State::InKnowledgeTest && currentState != State::ShowingResult) return;
        
        // 根据得分给予历练点
        int expReward = CalculateExperienceReward();
        
        // 添加到对应的魔法体系
        if (magicSystems.find(currentMagicType) != magicSystems.end()) {
            magicSystems[currentMagicType]->AddExperience(expReward);
        }
        
        currentState = State::Idle;
        if (onKnowledgeTestEnd) onKnowledgeTestEnd(currentMagicType, expReward, score, totalQuestions);
    }
    
    // 获取指定魔法类型的问题
    std::vector<KnowledgeQuestion*> GetQuestionsByMagicType(MagicSystem::MagicType type) {
        std::vector<KnowledgeQuestion*> result;
        
        std::string category = MagicTypeToString(type);
        for (const auto& question : knowledgeQuestions) {
            if (question->GetCategory() == category) {
                result.push_back(question.get());
            }
        }
        
        return result;
    }
    
    // 获取魔法体系
    MagicSystem* GetMagicSystem(MagicSystem::MagicType type) {
        auto it = magicSystems.find(type);
        if (it != magicSystems.end()) {
            return it->second.get();
        }
        return nullptr;
    }
    
    // 获取所有魔法体系
    const std::unordered_map<MagicSystem::MagicType, std::unique_ptr<MagicSystem>>& GetMagicSystems() const {
        return magicSystems;
    }
    
    // 事件回调
    std::function<void()> onStoryStart;
    std::function<void()> onStoryEnd;
    std::function<void(MagicSystem::MagicType)> onKnowledgeTestStart;
    std::function<void(MagicSystem::MagicType, int, int, int)> onKnowledgeTestEnd;
    
    bool IsActive() const { 
        return currentState != State::Idle; 
    }
    
private:
    StoryManager() = default;
    
    // 已解锁的剧情
    std::unordered_set<std::string> unlockedStories;
    
    enum class State {
        Idle,
        InStory,
        InKnowledgeTest,
        ShowingResult
    };
    
    void InitializeMagicSystems() {
        // 创建所有魔法体系
        magicSystems[MagicSystem::MagicType::Elemental] = std::make_unique<MagicSystem>(MagicSystem::MagicType::Elemental);
        magicSystems[MagicSystem::MagicType::SpaceTime] = std::make_unique<MagicSystem>(MagicSystem::MagicType::SpaceTime);
        magicSystems[MagicSystem::MagicType::LifeForce] = std::make_unique<MagicSystem>(MagicSystem::MagicType::LifeForce);
        magicSystems[MagicSystem::MagicType::Arcane] = std::make_unique<MagicSystem>(MagicSystem::MagicType::Arcane);
        magicSystems[MagicSystem::MagicType::Shadow] = std::make_unique<MagicSystem>(MagicSystem::MagicType::Shadow);
        magicSystems[MagicSystem::MagicType::Light] = std::make_unique<MagicSystem>(MagicSystem::MagicType::Light);
        
        // 设置升级回调
        for (auto& pair : magicSystems) {
            pair.second->onLevelUp = [this, type = pair.first](int level) {
                OnMagicSystemLevelUp(type, level);
            };
        }
    }
    
    void InitializeStories() {
        // 创建剧情
        CreateIntroStory();
        CreateMysteryEncounter();
        //CreateElementalStory();
        //CreateSpaceTimeStory();
    }
    
    void InitializeQuestions() {
        // 创建知识问答问题
        CreateElementalQuestions();
        CreateSpaceTimeQuestions();
        CreateLifeForceQuestions();
        CreateArcaneQuestions();
        CreateShadowQuestions();
        CreateLightQuestions();
    }
    
    void LoadStoryAssets() {
        auto& resourceManager = ResourceManager::GetInstance();
        
        // 加载对话背景
        resourceManager.LoadResource("assets/story_background.png", 
            ResourceType::Bitmap, "StoryBackground");
        
        // 加载角色立绘
        resourceManager.LoadResource("assets/character_mysterious.png",
            ResourceType::Bitmap, "CharacterMysterious");
        resourceManager.LoadResource("assets/character_sage.png",
            ResourceType::Bitmap, "CharacterSage");
        resourceManager.LoadResource("assets/character_elemental.png",
            ResourceType::Bitmap, "CharacterElemental");
        
        // 加载UI元素
        resourceManager.LoadResource("assets/story_choice_bg.png",
            ResourceType::Bitmap, "StoryChoiceBg");
        resourceManager.LoadResource("assets/question_bg.png",
            ResourceType::Bitmap, "QuestionBg");
    }
    
    void CreateIntroStory() {
        auto story = std::make_unique<StoryNode>("intro_story");
        
        // 第一段对话
        Dialogue dialogue1;
        dialogue1.characterName = "???";
        dialogue1.characterId = "mysterious";
        dialogue1.text = "欢迎，星际幸存者。我观察你很久了...";
        dialogue1.background = "StoryBackground";
        story->AddDialogue(dialogue1);
        
        // 第二段对话
        Dialogue dialogue2;
        dialogue2.characterName = "神秘声音";
        dialogue2.characterId = "mysterious";
        dialogue2.text = "在这片星域中，隐藏着古老的知识和力量。";
        dialogue2.background = "StoryBackground";
        story->AddDialogue(dialogue2);
        
        // 第三段对话
        Dialogue dialogue3;
        dialogue3.characterName = "神秘声音";
        dialogue3.characterId = "mysterious";
        dialogue3.text = "要获得这些力量，你需要通过考验。";
        dialogue3.background = "StoryBackground";
        dialogue3.choices = {"我准备好了", "让我再准备一下"};
        dialogue3.onChoiceSelected = [](int choice) {
            if (choice == 0) {
                // 开始知识问答
                StoryManager::GetInstance().StartKnowledgeTest(
                    GetRandomMagicType()
                );
            }
        };
        story->AddDialogue(dialogue3);
        
        story->SetEndNode(true);
        stories["intro_story"] = std::move(story);
    }
    
    void CreateMysteryEncounter() {
        auto story = std::make_unique<StoryNode>("mystery_encounter");
        
        Dialogue dialogue1;
        dialogue1.characterName = "古代贤者";
        dialogue1.characterId = "sage";
        dialogue1.text = "在这片星域，魔法与科技曾经共存。";
        dialogue1.background = "StoryBackground";
        story->AddDialogue(dialogue1);
        
        Dialogue dialogue2;
        dialogue2.characterName = "古代贤者";
        dialogue2.characterId = "sage";
        dialogue2.text = "但一场灾难使魔法知识失传了...";
        dialogue2.background = "StoryBackground";
        story->AddDialogue(dialogue2);
        
        Dialogue dialogue3;
        dialogue3.characterName = "古代贤者";
        dialogue3.characterId = "sage";
        dialogue3.text = "如果你能回答我的问题，我将传授你一些知识。";
        dialogue3.background = "StoryBackground";
        story->AddDialogue(dialogue3);
        
        story->SetEndNode(true);
        stories["mystery_encounter"] = std::move(story);
    }
    
    void CreateElementalQuestions() {
        // 元素魔法问题
        auto question1 = std::make_unique<KnowledgeQuestion>(
            "elemental_1", 
            "以下哪种元素组合能产生最强的爆炸？",
            "Elemental"
        );
        question1->AddAnswer("火 + 风", true, "火借风势，风助火威");
        question1->AddAnswer("水 + 土", false, "这会产生泥浆");
        question1->AddAnswer("火 + 水", false, "水火不相容");
        question1->AddAnswer("风 + 土", false, "这会产生沙尘暴");
        knowledgeQuestions.push_back(std::move(question1));
        
        auto question2 = std::make_unique<KnowledgeQuestion>(
            "elemental_2",
            "哪个元素最适合防御？",
            "Elemental"
        );
        question2->AddAnswer("土", true, "土元素提供坚实的防御");
        question2->AddAnswer("火", false, "火元素主要用于攻击");
        question2->AddAnswer("水", false, "水元素擅长治疗和净化");
        question2->AddAnswer("风", false, "风元素擅长速度和躲避");
        knowledgeQuestions.push_back(std::move(question2));
        
        auto question3 = std::make_unique<KnowledgeQuestion>(
            "elemental_3",
            "水元素的最高级应用是什么？",
            "Elemental"
        );
        question3->AddAnswer("生命之水", true, "可以治愈一切伤势");
        question3->AddAnswer("冰封万物", false, "这是中级应用");
        question3->AddAnswer("控制海洋", false, "这是高级应用");
        question3->AddAnswer("净化污染", false, "这是基础应用");
        knowledgeQuestions.push_back(std::move(question3));
    }
    
    void CreateSpaceTimeQuestions() {
        auto question1 = std::make_unique<KnowledgeQuestion>(
            "spacetime_1",
            "时空魔法中最危险的应用是什么？",
            "SpaceTime"
        );
        question1->AddAnswer("创造时间悖论", true, "可能导致现实崩溃");
        question1->AddAnswer("时间旅行", false, "虽然危险但有控制方法");
        question1->AddAnswer("空间折叠", false, "需要巨大能量但不危险");
        question1->AddAnswer("黑洞生成", false, "破坏性强但不是最危险");
        knowledgeQuestions.push_back(std::move(question1));
        
        auto question2 = std::make_unique<KnowledgeQuestion>(
            "spacetime_2",
            "如何安全地停止一个时间减缓法术？",
            "SpaceTime"
        );
        question2->AddAnswer("逐渐减小时间曲率", true, "避免时间震荡");
        question2->AddAnswer("立即解除法术", false, "可能导致时间断层");
        question2->AddAnswer("逆转法术方向", false, "可能产生时间漩涡");
        question2->AddAnswer("什么都不做", false, "法术会自然消散");
        knowledgeQuestions.push_back(std::move(question2));
    }
    
    void CreateLifeForceQuestions() {
        auto question1 = std::make_unique<KnowledgeQuestion>(
            "lifeforce_1",
            "生命魔法的基本原则是什么？",
            "LifeForce"
        );
        question1->AddAnswer("维持生命平衡", true, "所有生命魔法都基于平衡");
        question1->AddAnswer("创造生命", false, "这是高级应用不是原则");
        question1->AddAnswer("治疗伤病", false, "这是应用之一");
        question1->AddAnswer("控制生物", false, "这是禁忌魔法");
        knowledgeQuestions.push_back(std::move(question1));
    }
    
    void CreateArcaneQuestions() {
        auto question1 = std::make_unique<KnowledgeQuestion>(
            "arcane_1",
            "奥术能量的本质是什么？",
            "Arcane"
        );
        question1->AddAnswer("纯粹的可能性", true, "奥术是未定义的能量");
        question1->AddAnswer("精神力量", false, "那是灵能魔法");
        question1->AddAnswer("宇宙辐射", false, "那是星界魔法");
        question1->AddAnswer("元素精华", false, "那是元素魔法");
        knowledgeQuestions.push_back(std::move(question1));
    }
    
    void CreateShadowQuestions() {
        auto question1 = std::make_unique<KnowledgeQuestion>(
            "shadow_1",
            "暗影魔法最危险的地方在于？",
            "Shadow"
        );
        question1->AddAnswer("会腐蚀施法者的灵魂", true, "长期使用会被暗影侵蚀");
        question1->AddAnswer("消耗大量生命力", false, "这是代价但不是最危险");
        question1->AddAnswer("难以控制", false, "只要训练就能控制");
        question1->AddAnswer("会被光明魔法克制", false, "这是特性不是危险");
        knowledgeQuestions.push_back(std::move(question1));
    }
    
    void CreateLightQuestions() {
        auto question1 = std::make_unique<KnowledgeQuestion>(
            "light_1",
            "光明魔法的最高境界是什么？",
            "Light"
        );
        question1->AddAnswer("无条件的爱与慈悲", true, "光明魔法的本质");
        question1->AddAnswer("绝对的力量", false, "力量不是目的");
        question1->AddAnswer("完美的防御", false, "防御只是手段");
        question1->AddAnswer("永恒的守护", false, "守护是责任不是境界");
        knowledgeQuestions.push_back(std::move(question1));
    }
    
    void RenderStory(WinRTGraphicsContext* context) {
        if (currentStoryNode.empty()) return;
        
        auto nodeIt = storyNodes.find(currentStoryNode);
        if (nodeIt == storyNodes.end()) return;
        
        StoryNode* node = nodeIt->second.get();
        if (currentDialogueIndex >= node->GetDialogues().size()) return;
        
        const Dialogue& dialogue = node->GetDialogues()[currentDialogueIndex];
        
        // 绘制背景
        auto bgAsset = ResourceManager::GetInstance().GetResourceAs<ArtResource>(dialogue.background);
        if (bgAsset) {
            bgAsset->Render(context, RectF(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
        } else {
            // 默认背景
            context->FillRectangle(RectF(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT), 
                ColorF(0.1f, 0.1f, 0.2f));
        }
        
        // 绘制角色立绘
        if (!dialogue.characterId.empty()) {
            auto charAsset = ResourceManager::GetInstance().GetResourceAs<ArtResource>(
                "Character" + Capitalize(dialogue.characterId));
            if (charAsset) {
                charAsset->Render(context, RectF(100, 150, 300, 450));
            }
        }
        
        // 绘制对话框
        context->FillRectangle(RectF(50, 400, 750, 550),
            ColorF(0, 0, 0, 0.7f));
        
        // 绘制角色名
        if (!dialogue.characterName.empty()) {
            // 绘制角色名框
            context->FillRectangle(RectF(50, 370, 200, 400),
                ColorF(0.3f, 0.2f, 0.5f));
        }
        
        // 使用StoryView显示文本
        if (storyView) {
            // 确保StoryView有正确的文本
            if (!storyView->IsTextComplete() || currentDialogueIndex != lastDialogueIndex) {
                storyView->SetText(dialogue.text);
                lastDialogueIndex = currentDialogueIndex;
            }
            
            // 获取当前显示的文本
            std::string displayedText = storyView->GetDisplayedText();
            // 这里可以使用游戏的文本渲染系统来绘制displayedText
        }
        
        // 绘制选项（如果有）
        if (!currentChoices.empty()) {
            float choiceY = 500;
            for (size_t i = 0; i < currentChoices.size(); ++i) {
                auto choiceRect = RectF(100, choiceY, 700, choiceY + 40);
                
                // 鼠标悬停效果
                if (currentChoiceIndex == static_cast<int>(i)) {
                    context->FillRectangle(choiceRect, ColorF(0.3f, 0.3f, 0.5f, 0.5f));
                } else {
                    context->FillRectangle(choiceRect, ColorF(0.2f, 0.2f, 0.4f, 0.5f));
                }
                
                choiceY += 50;
            }
        }
    }
    
    void RenderKnowledgeTest(WinRTGraphicsContext* context) {
        if (currentQuestionIndex >= testQuestions.size()) return;
        
        KnowledgeQuestion* question = testQuestions[currentQuestionIndex];
        if (!question) return;
        
        // 绘制背景
        auto bgAsset = ResourceManager::GetInstance().GetResourceAs<ArtResource>("QuestionBg");
        if (bgAsset) {
            bgAsset->Render(context, RectF(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
        } else {
            context->FillRectangle(RectF(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT),
                ColorF(0.15f, 0.15f, 0.25f));
        }
        
        // 绘制标题
        std::wstring title = L"知识考验 - " + StringToWString(MagicTypeToString(currentMagicType));
        // 绘制文本...
        
        // 绘制进度
        std::wstring progress = std::to_wstring(currentQuestionIndex + 1) + 
            L" / " + std::to_wstring(totalQuestions);
        
        // 绘制问题
        std::wstring questionText = StringToWString(question->GetQuestion());
        // 绘制文本...
        
        // 绘制答案选项
        float answerY = 250;
        const auto& answers = question->GetAnswers();
        
        for (size_t i = 0; i < answers.size(); ++i) {
            auto answerRect = RectF(100, answerY, 700, answerY + 40);
            
            // 绘制答案框
            context->FillRectangle(answerRect, ColorF(0.2f, 0.2f, 0.3f, 0.8f));
            
            // 绘制答案文本
            std::wstring answerText = StringToWString(answers[i].text);
            // 绘制文本...
            
            answerY += 60;
        }
        
        // 显示反馈（如果正在显示）
        if (showFeedback) {
            RenderAnswerFeedback(context);
        }
    }
    
    void RenderAnswerFeedback(WinRTGraphicsContext* context) {
        if (currentQuestionIndex >= testQuestions.size()) return;
        
        KnowledgeQuestion* question = testQuestions[currentQuestionIndex];
        if (!question) return;
        
        // 绘制半透明覆盖层
        context->FillRectangle(RectF(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT),
            ColorF(0, 0, 0, 0.7f));
        
        // 绘制反馈框
        context->FillRectangle(RectF(150, 150, 650, 450),
            ColorF(0.1f, 0.1f, 0.2f, 0.9f));
        
        // 获取正确答案
        int correctIndex = question->GetCorrectAnswerIndex();
        if (correctIndex >= 0 && correctIndex < question->GetAnswers().size()) {
            const auto& correctAnswer = question->GetAnswers()[correctIndex];
            
            // 显示结果
            std::wstring resultText = L"正确答案: " + StringToWString(correctAnswer.text);
            // 绘制文本...
            
            // 显示解释
            if (!correctAnswer.explanation.empty()) {
                std::wstring explanation = StringToWString(correctAnswer.explanation);
                // 绘制文本...
            }
        }
        
        // 显示继续按钮
        resultContinueButton = RectF(350, 400, 450, 440);
        context->FillRectangle(resultContinueButton, ColorF(0.2f, 0.4f, 0.6f));
    }
    
    void RenderTestResult(WinRTGraphicsContext* context) {
        // 绘制结果界面
        context->FillRectangle(RectF(0, 0, 800, 600),
            ColorF(0.1f, 0.1f, 0.2f, 0.9f));
        
        // 绘制结果框
        context->FillRectangle(RectF(200, 200, 600, 400),
            ColorF(0.15f, 0.15f, 0.25f, 0.95f));
        
        // 显示得分
        std::wstring scoreText = L"得分: " + std::to_wstring(score) + 
            L" / " + std::to_wstring(totalQuestions);
        // 绘制文本...
        
        // 计算历练点奖励
        int expReward = CalculateExperienceReward();
        std::wstring rewardText = L"获得历练点: " + std::to_wstring(expReward);
        // 绘制文本...
        
        // 显示继续按钮
        resultContinueButton = RectF(350, 350, 450, 390);
        context->FillRectangle(resultContinueButton, ColorF(0.2f, 0.4f, 0.6f));
    }
    
    void HandleStoryInput(int mouseX, int mouseY) {
        if (!currentChoices.empty()) {
            // 处理选项选择
            float choiceY = 500;
            for (size_t i = 0; i < currentChoices.size(); ++i) {
                auto choiceRect = RectF(100, choiceY, 700, choiceY + 40);
                
                if (mouseX >= choiceRect.left && mouseX <= choiceRect.right &&
                    mouseY >= choiceRect.top && mouseY <= choiceRect.bottom) {
                    SelectChoice(static_cast<int>(i));
                    return;
                }
                choiceY += 50;
            }
        } else {
            // 点击继续下一段对话
            NextDialogue();
        }
    }
    
    void HandleKnowledgeTestInput(int mouseX, int mouseY) {
        if (showFeedback) {
            // 反馈显示期间不处理输入
            return;
        }
        
        if (currentQuestionIndex >= testQuestions.size()) return;
        
        KnowledgeQuestion* question = testQuestions[currentQuestionIndex];
        if (!question) return;
        
        // 检查点击了哪个答案
        float answerY = 250;
        const auto& answers = question->GetAnswers();
        
        for (size_t i = 0; i < answers.size(); ++i) {
            auto answerRect = RectF(100, answerY, 700, answerY + 40);
            
            if (mouseX >= answerRect.left && mouseX <= answerRect.right &&
                mouseY >= answerRect.top && mouseY <= answerRect.bottom) {
                AnswerQuestion(static_cast<int>(i));
                return;
            }
            answerY += 60;
        }
    }
    
    void ShowCurrentQuestion() {
        if (currentQuestionIndex < testQuestions.size()) {
            showFeedback = false;
            feedbackTimer = 0;
        } else {
            // 所有问题回答完毕
            ShowTestResult();
        }
    }
    
    void ShowAnswerFeedback(KnowledgeQuestion* question, int selectedIndex) {
        // 这里可以存储反馈信息用于渲染
        lastSelectedAnswer = selectedIndex;
        lastQuestion = question;
    }
    
    void ShowTestResult() {
        currentState = State::ShowingResult;
    }
    
    int CalculateExperienceReward() const {
        // 根据得分计算历练点奖励
        float percentage = static_cast<float>(score) / totalQuestions;
        
        if (percentage >= 1.0f) {     // 全对: 100点
            return 100;
        } else if (percentage >= 0.8f) { // 80%以上: 80点
            return 80;
        } else if (percentage >= 0.6f) { // 60%以上: 60点
            return 60;
        } else if (percentage >= 0.4f) { // 40%以上: 40点
            return 40;
        } else {                     // 低于40%: 20点
            return 20;
        }
    }
    
    void GiveStoryReward() {
        // 根据故事给予奖励
        if (currentStoryId == "elemental_story") {
            auto system = GetMagicSystem(MagicSystem::MagicType::Elemental);
            if (system) {
                system->AddExperience(50);
            }
        } else if (currentStoryId == "spacetime_story") {
            auto system = GetMagicSystem(MagicSystem::MagicType::SpaceTime);
            if (system) {
                system->AddExperience(50);
            }
        }
    }
    
    void OnMagicSystemLevelUp(MagicSystem::MagicType type, int level) {
        // 魔法体系升级时的处理
        // 可以在这里解锁新能力或给予通知
    }
    
    bool CheckStoryCondition(const std::string& storyId) {
        // 检查故事触发条件
        // 简化实现：检查玩家是否满足某些条件
        return true;
    }
    
    static MagicSystem::MagicType GetRandomMagicType() {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dist(0, 5);
        
        int index = dist(gen);
        return static_cast<MagicSystem::MagicType>(index);
    }
    
    std::string MagicTypeToString(MagicSystem::MagicType type) {
        switch (type) {
        case MagicSystem::MagicType::Elemental: return "Elemental";
        case MagicSystem::MagicType::SpaceTime: return "SpaceTime";
        case MagicSystem::MagicType::LifeForce: return "LifeForce";
        case MagicSystem::MagicType::Arcane: return "Arcane";
        case MagicSystem::MagicType::Shadow: return "Shadow";
        case MagicSystem::MagicType::Light: return "Light";
        default: return "Unknown";
        }
    }
    
    std::string Capitalize(const std::string& str) {
        if (str.empty()) return str;
        std::string result = str;
        result[0] = std::toupper(result[0]);
        return result;
    }
    
    std::wstring StringToWString(const std::string& str) {
        if (str.empty()) return L"";
        int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
        std::wstring wstrTo(size_needed, 0);
        MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
        return wstrTo;
    }
    
    void LoadCurrentStoryNode() {
        // 加载当前节点需要的资源
        auto nodeIt = storyNodes.find(currentStoryNode);
        if (nodeIt == storyNodes.end()) return;
        
        StoryNode* node = nodeIt->second.get();
        if (currentDialogueIndex >= node->GetDialogues().size()) return;
        
        const Dialogue& dialogue = node->GetDialogues()[currentDialogueIndex];
        
        // 加载背景和角色资源
        if (!dialogue.background.empty()) {
            auto& ResourceManager = ResourceManager::GetInstance();
            // TODO : LoadResource
            //if (!ResourceManager.HasAsset(dialogue.background)) {
                // 异步加载资源
            //}
        }
    }
    
    State currentState = State::Idle;
    std::string currentStoryId;
    std::string currentStoryNode;
    int currentDialogueIndex = 0;
    int lastDialogueIndex = -1; // 用于跟踪上次显示的对话索引
    std::vector<std::pair<std::string, std::string>> currentChoices;
    int currentChoiceIndex = -1;
    
    // StoryView用于逐个字显示文本
    std::unique_ptr<StoryView> storyView;
    
    MagicSystem::MagicType currentMagicType;
    std::vector<KnowledgeQuestion*> testQuestions;
    int currentQuestionIndex = 0;
    int score = 0;
    int totalQuestions = 0;
    
    bool showFeedback = false;
    float feedbackTimer = 0;
    KnowledgeQuestion* lastQuestion = nullptr;
    int lastSelectedAnswer = -1;
    
    bool autoAdvance = false;
    float autoAdvanceTimer = 0;
    float autoAdvanceTime = 3.0f; // 3秒后自动继续
    
    RectF resultContinueButton;
    
    std::unordered_map<std::string, std::unique_ptr<StoryNode>> stories;
    std::unordered_map<std::string, std::unique_ptr<StoryNode>> storyNodes;
    std::vector<std::unique_ptr<KnowledgeQuestion>> knowledgeQuestions;
    std::unordered_map<MagicSystem::MagicType, std::unique_ptr<MagicSystem>> magicSystems;
};