export module StarSurvivor.Systems.Story.StoryManager;

import std;

import Framework;
import StarSurvivor.Game.Views.StoryView;
import GameFramework.UI.Views.ViewManager;
import StarSurvivor.Systems.Story.StoryNode;
import StarSurvivor.Systems.Magic.MagicManager;
import StarSurvivor.Balance;
import StarSurvivor.Systems.Story.KnowledgeQuestion;
import StarSurvivor.Systems.Story.JsonParser;

export class StoryManager {
public:
    enum class State {
        Idle,           // 空闲状态
        InStory,        // 正在显示故事
        InKnowledgeTest, // 正在进行知识问答
        ShowingResult   // 正在显示测试结果
    };

    State state = State::Idle;
    std::string currentStoryId;
    std::string currentNodeId;
    int currentDialogueIndex = 0;
    int currentChoiceIndex = -1;
    std::vector<std::unique_ptr<KnowledgeQuestion>> currentQuestions;
    int knowledgeTestMagicType = -1;  // 当前知识测验对应的魔法体系
    std::string lastRenderedText;  // 已渲染的对话文本（防每帧重置）
    int currentQuestionIndex = 0;
    int correctAnswers = 0;
    bool showFeedback = false;
    std::string feedbackText;
    bool isFeedbackCorrect = false;
    float feedbackTimer = 0.0f;
    const float feedbackDuration = 2.0f;

    std::unordered_map<std::string, std::unique_ptr<StoryNode>> storyNodes;
    std::unordered_map<std::string, std::vector<std::string>> storyNodeMap; // 故事ID到节点ID的映射
    std::vector<std::unique_ptr<KnowledgeQuestion>> knowledgeQuestions;
    std::vector<std::string> availableStories;
    std::vector<std::string> unlockedStories;

    std::shared_ptr<StoryView> storyView;  // 由 ViewManager 注册的实例懒绑定

    std::function<void()> onStoryStart;
    std::function<void()> onStoryEnd;
    std::function<void()> onKnowledgeTestStart;
    std::function<void()> onKnowledgeTestEnd;

    static StoryManager& GetInstance() {
        static StoryManager instance;
        return instance;
    }

    void Initialize() {
        // 初始化魔法管理器
        MagicManager::GetInstance().Initialize();
        InitializeStories();
        InitializeQuestions();
        LoadStoryAssets();
        // StoryView 由 StoryScene 注册到 ViewManager，此处懒绑定
    }

    void UnlockStoryForLevel(int level) {
        // 根据关卡解锁故事
        // 这里简化处理，实际可以根据配置文件或游戏进度解锁
        if (level >= 1 && std::find(unlockedStories.begin(), unlockedStories.end(), "intro_story") == unlockedStories.end()) {
            unlockedStories.push_back("intro_story");
        }
        if (level >= 2 && std::find(unlockedStories.begin(), unlockedStories.end(), "mystery_encounter") == unlockedStories.end()) {
            unlockedStories.push_back("mystery_encounter");
        }
    }

    void StartMysteryStory() {
        if (unlockedStories.empty()) return;

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> distrib(0, unlockedStories.size() - 1);
        std::string storyId = unlockedStories[distrib(gen)];
        StartStory(storyId);
    }

    void StartStory(const std::string& storyId) {
        currentStoryId = storyId;
        currentNodeId = storyId + "_start";
        currentDialogueIndex = 0;
        currentChoiceIndex = -1;
        state = State::InStory;

        if (onStoryStart) {
            onStoryStart();
        }
    }

    void NextDialogue() {
        if (state != State::InStory) return;

        auto nodeIt = storyNodes.find(currentNodeId);
        if (nodeIt == storyNodes.end()) return;

        auto& node = nodeIt->second;
        if (currentDialogueIndex < node->dialogues.size() - 1) {
            currentDialogueIndex++;
        } else {
            // 对话结束，显示选项
            currentChoiceIndex = 0;
        }
    }

    void SelectChoice(int choiceIndex) {
        if (state != State::InStory || currentChoiceIndex == -1) return;

        auto nodeIt = storyNodes.find(currentNodeId);
        if (nodeIt == storyNodes.end()) return;

        auto& node = nodeIt->second;
        if (choiceIndex >= 0 && choiceIndex < node->choices.size()) {
            // 处理选择
            std::string nextNodeId = node->nextNodeId;
            if (!nextNodeId.empty()) {
                currentNodeId = nextNodeId;
                currentDialogueIndex = 0;
                currentChoiceIndex = -1;
            } else {
                // 故事结束
                EndStory();
            }
        }
    }

    void StartKnowledgeTest(int magicType) {
        knowledgeTestMagicType = magicType;
        currentQuestions.clear();
        currentQuestionIndex = 0;
        correctAnswers = 0;
        showFeedback = false;
        feedbackText = "";
        feedbackTimer = 0.0f;

        // 根据魔法类型选择问题
        std::string category = MagicTypeToString(magicType);
        for (const auto& question : knowledgeQuestions) {
            if (question->category == category) {
                currentQuestions.push_back(std::make_unique<KnowledgeQuestion>(*question));
            }
        }

        // 如果没有足够的问题，随机选择一些
        if (currentQuestions.size() < 3) {
            std::random_device rd;
            std::mt19937 gen(rd());
            std::shuffle(knowledgeQuestions.begin(), knowledgeQuestions.end(), gen);
            
            for (const auto& question : knowledgeQuestions) {
                if (currentQuestions.size() >= 3) break;
                currentQuestions.push_back(std::make_unique<KnowledgeQuestion>(*question));
            }
        }

        state = State::InKnowledgeTest;

        if (onKnowledgeTestStart) {
            onKnowledgeTestStart();
        }
    }

    void AnswerQuestion(int answerIndex) {
        if (state != State::InKnowledgeTest || currentQuestionIndex >= currentQuestions.size()) return;

        auto& question = currentQuestions[currentQuestionIndex];
        bool isCorrect = question->CheckAnswer(answerIndex);
        
        if (isCorrect) {
            correctAnswers++;
        }

        // 显示答案反馈
        showFeedback = true;
        feedbackText = isCorrect ? "回答正确！" : "回答错误。" + question->GetExplanation(answerIndex);
        isFeedbackCorrect = isCorrect;
        feedbackTimer = 0.0f;
    }

    void EndStory() {
        state = State::Idle;
        currentStoryId = "";
        currentNodeId = "";
        currentDialogueIndex = 0;
        currentChoiceIndex = -1;

        if (onStoryEnd) {
            onStoryEnd();
        }

        // 随机选择一个魔法类型进行知识测试
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> distrib(0, 5); // 0-5对应6种魔法类型
        int magicType = distrib(gen);
        StartKnowledgeTest(magicType);
    }

    void EndKnowledgeTest() {
        state = State::ShowingResult;

        // 按正确数奖励对应魔法体系经验
        if (knowledgeTestMagicType >= 0 && correctAnswers > 0) {
            MagicManager::GetInstance().AddExperience(
                static_cast<MagicSystem::MagicType>(knowledgeTestMagicType),
                correctAnswers * MagicXpPerCorrectAnswer);
        }

        if (onKnowledgeTestEnd) {
            onKnowledgeTestEnd();
        }
    }

    void Update(float deltaTime) {
        switch (state) {
        case State::InStory:
            if (storyView) {
                storyView->Update(deltaTime);
            }
            break;
        case State::InKnowledgeTest:
            if (showFeedback) {
                feedbackTimer += deltaTime;
                if (feedbackTimer >= feedbackDuration) {
                    showFeedback = false;
                    currentQuestionIndex++;
                    if (currentQuestionIndex >= currentQuestions.size()) {
                        EndKnowledgeTest();
                    }
                }
            }
            break;
        case State::ShowingResult:
            // 可以添加结果显示的计时器逻辑
            break;
        case State::Idle:
        default:
            break;
        }
    }

    void Render(WinRTGraphicsContext* context) {
        switch (state) {
        case State::InStory:
            RenderStory(context);
            break;
        case State::InKnowledgeTest:
            RenderKnowledgeTest(context);
            break;
        case State::ShowingResult:
            RenderTestResult(context);
            break;
        case State::Idle:
        default:
            break;
        }
    }

    void HandleInput(int mouseX, int mouseY, bool mouseDown) {
        if (!mouseDown) return;

        switch (state) {
        case State::InStory:
            HandleStoryInput(mouseX, mouseY);
            break;
        case State::InKnowledgeTest:
            HandleKnowledgeTestInput(mouseX, mouseY);
            break;
        case State::ShowingResult:
            HandleResultInput(mouseX, mouseY);
            break;
        case State::Idle:
        default:
            break;
        }
    }

    void UnlockAllStories() {
        unlockedStories = availableStories;
    }

private:
    StoryManager() {}
    StoryManager(const StoryManager&) = delete;
    StoryManager& operator=(const StoryManager&) = delete;



    void InitializeStories() {
        LoadStoriesFromConfig();
        if (availableStories.empty()) {
            // 如果配置文件加载失败，使用默认故事
            CreateIntroStory();
            CreateMysteryEncounterStory();
        }
    }

    void InitializeQuestions() {
        LoadQuestionsFromConfig();
        if (knowledgeQuestions.empty()) {
            // 如果配置文件加载失败，使用默认问题
            CreateElementalQuestions();
            CreateSpaceTimeQuestions();
            CreateLifeForceQuestions();
        }
    }

    void LoadStoriesFromConfig() {
        std::string configPath = FileUtil::ResolveFile("assets/config/stories.json");
        std::string jsonContent = JsonParser::ReadFile(configPath);
        if (jsonContent.empty()) {
            return;
        }
        
        // 简化的JSON解析，实际项目中应该使用更完善的JSON库
        // 这里假设配置文件格式正确
        std::unordered_map<std::string, std::string> storiesConfig = JsonParser::ParseString(jsonContent);
        for (const auto& [storyId, storyData] : storiesConfig) {
            // 解析单个故事
            std::unordered_map<std::string, std::string> storyConfig = JsonParser::ParseString(storyData);
            if (storyConfig.find("nodes") != storyConfig.end()) {
                std::string nodesData = storyConfig["nodes"];
                std::vector<std::string> nodes = JsonParser::ParseArray(nodesData);
                std::vector<std::string> storyNodeIds;
                for (const auto& nodeData : nodes) {
                    std::unordered_map<std::string, std::string> nodeConfig = JsonParser::ParseString(nodeData);
                    if (nodeConfig.find("id") != nodeConfig.end()) {
                        auto node = std::make_unique<StoryNode>();
                        node->id = nodeConfig["id"];
                        
                        if (nodeConfig.find("dialogues") != nodeConfig.end()) {
                            std::string dialoguesData = nodeConfig["dialogues"];
                            std::vector<std::string> dialogues = JsonParser::ParseArray(dialoguesData);
                            for (const auto& dialogueData : dialogues) {
                                std::unordered_map<std::string, std::string> dialogueConfig = JsonParser::ParseString(dialogueData);
                                Dialogue dialogue;
                                if (dialogueConfig.find("characterName") != dialogueConfig.end()) {
                                    dialogue.characterName = dialogueConfig["characterName"];
                                }
                                if (dialogueConfig.find("characterId") != dialogueConfig.end()) {
                                    dialogue.characterId = dialogueConfig["characterId"];
                                }
                                if (dialogueConfig.find("text") != dialogueConfig.end()) {
                                    dialogue.text = dialogueConfig["text"];
                                }
                                if (dialogueConfig.find("expression") != dialogueConfig.end()) {
                                    dialogue.expression = dialogueConfig["expression"];
                                }
                                if (dialogueConfig.find("background") != dialogueConfig.end()) {
                                    dialogue.background = dialogueConfig["background"];
                                }
                                if (dialogueConfig.find("choices") != dialogueConfig.end()) {
                                    std::string choicesData = dialogueConfig["choices"];
                                    dialogue.choices = JsonParser::ParseArray(choicesData);
                                }
                                node->AddDialogue(dialogue);
                            }
                        }
                        
                        if (nodeConfig.find("choices") != nodeConfig.end()) {
                            std::string choicesData = nodeConfig["choices"];
                            node->choices = JsonParser::ParseArray(choicesData);
                        }
                        
                        if (nodeConfig.find("nextNodeId") != nodeConfig.end()) {
                            node->nextNodeId = nodeConfig["nextNodeId"];
                        }
                        
                        if (nodeConfig.find("isEndNode") != nodeConfig.end()) {
                            node->isEndNode = (nodeConfig["isEndNode"] == "true");
                        }
                        
                        std::string nodeId = node->id;  // 必须在 move 前取出：std::move(node) 后 node 已为空指针
                        storyNodes[nodeId] = std::move(node);
                        storyNodeIds.push_back(nodeId);
                    }
                }
                storyNodeMap[storyId] = storyNodeIds;
                availableStories.push_back(storyId);
            }
        }
    }

    void LoadQuestionsFromConfig() {
        std::string configPath = FileUtil::ResolveFile("assets/config/questions.json");
        std::string jsonContent = JsonParser::ReadFile(configPath);
        if (jsonContent.empty()) {
            return;
        }
        
        // 简化的JSON解析，实际项目中应该使用更完善的JSON库
        // 这里假设配置文件格式正确
        std::unordered_map<std::string, std::string> questionsConfig = JsonParser::ParseString(jsonContent);
        for (const auto& [category, questionsData] : questionsConfig) {
            std::vector<std::string> questions = JsonParser::ParseArray(questionsData);
            for (const auto& questionData : questions) {
                std::unordered_map<std::string, std::string> questionConfig = JsonParser::ParseString(questionData);
                if (questionConfig.find("id") != questionConfig.end() && questionConfig.find("question") != questionConfig.end()) {
                    auto question = std::make_unique<KnowledgeQuestion>();
                    question->id = questionConfig["id"];
                    question->question = questionConfig["question"];
                    question->category = category;
                    
                    if (questionConfig.find("answers") != questionConfig.end()) {
                        std::string answersData = questionConfig["answers"];
                        std::vector<std::string> answers = JsonParser::ParseArray(answersData);
                        for (const auto& answerData : answers) {
                            std::unordered_map<std::string, std::string> answerConfig = JsonParser::ParseString(answerData);
                            if (answerConfig.find("text") != answerConfig.end() && answerConfig.find("isCorrect") != answerConfig.end()) {
                                std::string explanation = "";
                                if (answerConfig.find("explanation") != answerConfig.end()) {
                                    explanation = answerConfig["explanation"];
                                }
                                question->AddAnswer(
                                    answerConfig["text"],
                                    (answerConfig["isCorrect"] == "true"),
                                    explanation
                                );
                            }
                        }
                    }
                    
                    knowledgeQuestions.push_back(std::move(question));
                }
            }
        }
    }

    void CreateIntroStory() {
        auto startNode = std::make_unique<StoryNode>();
        startNode->id = "intro_story_start";
        startNode->isEndNode = false;

        Dialogue dialogue1;
        dialogue1.characterName = "神秘人";
        dialogue1.characterId = "mysterious";
        dialogue1.text = "欢迎来到星际幸存者，勇敢的冒险者。在这个充满未知的宇宙中，你将面临各种挑战和机遇。";
        dialogue1.expression = "neutral";
        dialogue1.background = "space";
        startNode->AddDialogue(dialogue1);

        Dialogue dialogue2;
        dialogue2.characterName = "神秘人";
        dialogue2.characterId = "mysterious";
        dialogue2.text = "在这里，你不仅需要强大的战斗力，还需要丰富的知识。只有掌握了宇宙的奥秘，你才能真正成为一名合格的星际幸存者。";
        dialogue2.expression = "serious";
        dialogue2.background = "space";
        startNode->AddDialogue(dialogue2);

        Dialogue dialogue3;
        dialogue3.characterName = "神秘人";
        dialogue3.characterId = "mysterious";
        dialogue3.text = "准备好了吗？你的冒险即将开始。";
        dialogue3.expression = "smile";
        dialogue3.background = "space";
        dialogue3.choices = {"我准备好了！", "让我再准备一下"};
        startNode->AddDialogue(dialogue3);

        startNode->AddChoice("我准备好了！", "");
        startNode->AddChoice("让我再准备一下", "");

        storyNodes[startNode->id] = std::move(startNode);
        std::vector<std::string> storyNodeIds = {"intro_story_start"};
        storyNodeMap["intro_story"] = storyNodeIds;
        availableStories.push_back("intro_story");
    }

    void CreateMysteryEncounterStory() {
        auto startNode = std::make_unique<StoryNode>();
        startNode->id = "mystery_encounter_start";
        startNode->isEndNode = false;

        Dialogue dialogue1;
        dialogue1.characterName = "智者";
        dialogue1.characterId = "sage";
        dialogue1.text = "你遇到了一位古老的智者，他看起来知道许多宇宙的秘密。";
        dialogue1.expression = "neutral";
        dialogue1.background = "ancient_temple";
        startNode->AddDialogue(dialogue1);

        Dialogue dialogue2;
        dialogue2.characterName = "智者";
        dialogue2.characterId = "sage";
        dialogue2.text = "年轻的冒险者，我可以传授你一些知识，但你需要通过我的考验。";
        dialogue2.expression = "serious";
        dialogue2.background = "ancient_temple";
        startNode->AddDialogue(dialogue2);

        Dialogue dialogue3;
        dialogue3.characterName = "智者";
        dialogue3.characterId = "sage";
        dialogue3.text = "你愿意接受我的考验吗？";
        dialogue3.expression = "questioning";
        dialogue3.background = "ancient_temple";
        dialogue3.choices = {"当然愿意！", "我需要考虑一下"};
        startNode->AddDialogue(dialogue3);

        startNode->AddChoice("当然愿意！", "");
        startNode->AddChoice("我需要考虑一下", "");

        storyNodes[startNode->id] = std::move(startNode);
        std::vector<std::string> storyNodeIds = {"mystery_encounter_start"};
        storyNodeMap["mystery_encounter"] = storyNodeIds;
        availableStories.push_back("mystery_encounter");
    }

    void CreateElementalQuestions() {
        auto question1 = std::make_unique<KnowledgeQuestion>();
        question1->id = "elemental_1";
        question1->question = "下列哪种元素不属于基本元素？";
        question1->category = "元素魔法";
        question1->AddAnswer("火", false, "火是基本元素之一。");
        question1->AddAnswer("水", false, "水是基本元素之一。");
        question1->AddAnswer("土", false, "土是基本元素之一。");
        question1->AddAnswer("钢铁", true, "钢铁是由其他元素组成的合金，不是基本元素。");
        knowledgeQuestions.push_back(std::move(question1));

        auto question2 = std::make_unique<KnowledgeQuestion>();
        question2->id = "elemental_2";
        question2->question = "元素魔法中，哪种元素通常与治疗相关？";
        question2->category = "元素魔法";
        question2->AddAnswer("火", false, "火元素通常与攻击和破坏相关。");
        question2->AddAnswer("水", true, "水元素通常与治疗和恢复相关。");
        question2->AddAnswer("风", false, "风元素通常与速度和敏捷相关。");
        question2->AddAnswer("土", false, "土元素通常与防御和稳定相关。");
        knowledgeQuestions.push_back(std::move(question2));
    }

    void CreateSpaceTimeQuestions() {
        auto question1 = std::make_unique<KnowledgeQuestion>();
        question1->id = "spacetime_1";
        question1->question = "爱因斯坦的相对论主要研究什么？";
        question1->category = "时空魔法";
        question1->AddAnswer("时间和空间的关系", true, "相对论主要研究时间和空间的相对性以及它们之间的关系。");
        question1->AddAnswer("物质的结构", false, "物质的结构主要是量子力学研究的内容。");
        question1->AddAnswer("宇宙的起源", false, "宇宙的起源主要是宇宙学研究的内容。");
        question1->AddAnswer("生命的起源", false, "生命的起源主要是生物学研究的内容。");
        knowledgeQuestions.push_back(std::move(question1));

        auto question2 = std::make_unique<KnowledgeQuestion>();
        question2->id = "spacetime_2";
        question2->question = "黑洞的形成与什么有关？";
        question2->category = "时空魔法";
        question2->AddAnswer("恒星的爆炸", true, "黑洞通常是由大质量恒星在生命末期发生超新星爆炸后形成的。");
        question2->AddAnswer("行星的碰撞", false, "行星碰撞通常不会形成黑洞。");
        question2->AddAnswer("星系的合并", false, "星系合并可能会影响黑洞，但不是黑洞形成的直接原因。");
        question2->AddAnswer("宇宙大爆炸", false, "宇宙大爆炸是宇宙的起源，不是黑洞形成的直接原因。");
        knowledgeQuestions.push_back(std::move(question2));
    }

    void CreateLifeForceQuestions() {
        auto question1 = std::make_unique<KnowledgeQuestion>();
        question1->id = "lifeforce_1";
        question1->question = "生命的基本单位是什么？";
        question1->category = "生命魔法";
        question1->AddAnswer("细胞", true, "细胞是生命的基本结构和功能单位。");
        question1->AddAnswer("分子", false, "分子是构成物质的基本单位，但不是生命的基本单位。");
        question1->AddAnswer("原子", false, "原子是构成分子的基本单位，但不是生命的基本单位。");
        question1->AddAnswer("器官", false, "器官是由细胞组成的，不是生命的基本单位。");
        knowledgeQuestions.push_back(std::move(question1));

        auto question2 = std::make_unique<KnowledgeQuestion>();
        question2->id = "lifeforce_2";
        question2->question = "光合作用的主要场所是？";
        question2->category = "生命魔法";
        question2->AddAnswer("线粒体", false, "线粒体是细胞呼吸的主要场所。");
        question2->AddAnswer("叶绿体", true, "叶绿体是植物进行光合作用的主要场所。");
        question2->AddAnswer("细胞核", false, "细胞核是细胞遗传信息的储存场所。");
        question2->AddAnswer("细胞质", false, "细胞质是细胞内除细胞核外的物质，但不是光合作用的主要场所。");
        knowledgeQuestions.push_back(std::move(question2));
    }

    void LoadStoryAssets() {
        // 这里可以添加加载故事相关资源的代码
        // 例如加载背景图片、角色立绘等
    }

    void RenderStory(WinRTGraphicsContext* context) {
        if (state != State::InStory) return;

        auto nodeIt = storyNodes.find(currentNodeId);
        if (nodeIt == storyNodes.end()) return;

        auto& node = nodeIt->second;
        if (currentDialogueIndex < node->dialogues.size()) {
            auto& dialogue = node->dialogues[currentDialogueIndex];
            
            // 渲染背景
            // 这里简化处理，实际应该加载并渲染背景图片
            
            // 渲染角色
            // 这里简化处理，实际应该加载并渲染角色立绘
            
            // 渲染对话文本（StoryView 经 ViewManager 渲染，此处只喂文本）
            if (!storyView) {
                storyView = ViewManager::GetInstance().GetView<StoryView>();
            }
            if (storyView) {
                // 仅在对话切换时重置文本，避免每帧 SetText 重置打字机动画
                if (lastRenderedText != dialogue.text) {
                    storyView->SetText(dialogue.text);
                    lastRenderedText = dialogue.text;
                }
            }
            
            // 渲染选项（如果有）
            if (currentChoiceIndex != -1 && !dialogue.choices.empty()) {
                // 渲染选项
                // 这里简化处理，实际应该渲染选项按钮
            }
        }
    }

    void RenderKnowledgeTest(WinRTGraphicsContext* context) {
        if (state != State::InKnowledgeTest) return;

        if (currentQuestionIndex < currentQuestions.size()) {
            if (!showFeedback) {
                auto& question = currentQuestions[currentQuestionIndex];
                
                // 渲染问题
                // 这里简化处理，实际应该渲染问题文本
                
                // 渲染答案选项
                // 这里简化处理，实际应该渲染答案选项按钮
            } else {
                // 渲染反馈
                // 这里简化处理，实际应该渲染反馈文本
            }
        }
    }

    void RenderTestResult(WinRTGraphicsContext* context) {
        if (state != State::ShowingResult) return;

        // 渲染测试结果
        // 这里简化处理，实际应该渲染测试结果界面
        
        // 计算得分
        int totalQuestions = currentQuestions.size();
        int score = (correctAnswers * 100) / totalQuestions;
        
        // 渲染得分
        // 这里简化处理，实际应该渲染得分文本
        
        // 计算奖励
        int experienceReward = CalculateExperienceReward(score);
        
        // 渲染奖励
        // 这里简化处理，实际应该渲染奖励文本
    }

    void HandleStoryInput(int mouseX, int mouseY) {
        if (currentChoiceIndex == -1) {
            NextDialogue();
        } else {
            // 处理选择
            // 这里简化处理，实际应该根据鼠标位置确定选择的选项
            SelectChoice(0);
        }
    }

    void HandleKnowledgeTestInput(int mouseX, int mouseY) {
        if (!showFeedback) {
            // 处理答案选择
            // 这里简化处理，实际应该根据鼠标位置确定选择的答案
            AnswerQuestion(0);
        }
    }

    void HandleResultInput(int mouseX, int mouseY) {
        // 处理结果界面的输入
        // 这里简化处理，实际应该根据鼠标位置确定用户的操作
        state = State::Idle;
    }

    int CalculateExperienceReward(int score) {
        if (score >= 90) {
            return 100;
        } else if (score >= 70) {
            return 75;
        } else if (score >= 50) {
            return 50;
        } else {
            return 25;
        }
    }

    std::string MagicTypeToString(int type) {
        switch (type) {
        case 0:
            return "元素魔法";
        case 1:
            return "时空魔法";
        case 2:
            return "生命魔法";
        case 3:
            return "奥术魔法";
        case 4:
            return "暗影魔法";
        case 5:
            return "光明魔法";
        default:
            return "未知魔法";
        }
    }

    // 根据故事ID获取所有节点ID
    const std::vector<std::string>& GetStoryNodeIds(const std::string& storyId) const {
        static std::vector<std::string> emptyVector;
        auto it = storyNodeMap.find(storyId);
        if (it != storyNodeMap.end()) {
            return it->second;
        }
        return emptyVector;
    }

    // 根据节点ID获取节点
    StoryNode* GetStoryNode(const std::string& nodeId) {
        auto it = storyNodes.find(nodeId);
        if (it != storyNodes.end()) {
            return it->second.get();
        }
        return nullptr;
    }

    // 获取故事的起始节点
    StoryNode* GetStoryStartNode(const std::string& storyId) {
        auto it = storyNodeMap.find(storyId);
        if (it != storyNodeMap.end() && !it->second.empty()) {
            return GetStoryNode(it->second[0]);
        }
        return nullptr;
    }

    // 检查故事是否存在
    bool StoryExists(const std::string& storyId) const {
        return storyNodeMap.find(storyId) != storyNodeMap.end();
    }

    // 获取故事节点数量
    size_t GetStoryNodeCount(const std::string& storyId) const {
        auto it = storyNodeMap.find(storyId);
        if (it != storyNodeMap.end()) {
            return it->second.size();
        }
        return 0;
    }
};