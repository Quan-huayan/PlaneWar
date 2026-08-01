module;

#include "macros.h"

export module StarSurvivor.Systems.Story.StoryNode;

import std;

import StarSurvivor.Systems.Story.Dialogue;

export class StoryNode {
public:
    std::string id;
    std::vector<Dialogue> dialogues;
    std::vector<std::string> choices;
    std::string nextNodeId;
    bool isEndNode = false;

    void AddDialogue(const Dialogue& dialogue) {
        dialogues.push_back(dialogue);
    }

    void AddChoice(const std::string& choiceText, const std::string& nextNodeId) {
        choices.push_back(choiceText);
        this->nextNodeId = nextNodeId;
    }
};