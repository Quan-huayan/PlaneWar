module;

#include "../../pch.h"

export module StarSurvivor.Systems.Story.KnowledgeQuestion;

import <string>;
import <vector>;

export struct KnowledgeQuestion {
    std::string id;
    std::string question;
    std::string category;
    
    struct Answer {
        std::string text;
        bool isCorrect;
        std::string explanation;
    };
    
    std::vector<Answer> answers;
    
    void AddAnswer(const std::string& text, bool isCorrect, const std::string& explanation) {
        answers.push_back({text, isCorrect, explanation});
    }
    
    bool CheckAnswer(int answerIndex) const {
        if (answerIndex >= 0 && answerIndex < answers.size()) {
            return answers[answerIndex].isCorrect;
        }
        return false;
    }
    
    const std::string& GetExplanation(int answerIndex) const {
        if (answerIndex >= 0 && answerIndex < answers.size()) {
            return answers[answerIndex].explanation;
        }
        static const std::string emptyExplanation = "";
        return emptyExplanation;
    }
};