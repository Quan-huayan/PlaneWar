module;

#include "../../pch.h"

export module StarSurvivor.Systems.Story.JsonParser;

import <string>;
import <vector>;
import <unordered_map>;
import <cstdio>;
import <sstream>;
import <algorithm>;

export class JsonParser {
public:
    static std::unordered_map<std::string, std::string> ParseString(const std::string& json) {
        std::unordered_map<std::string, std::string> result;
        std::string trimmed = Trim(json);
        
        if (trimmed.empty() || trimmed[0] != '{' || trimmed.back() != '}') {
            return result;
        }
        
        trimmed = trimmed.substr(1, trimmed.size() - 2);
        std::vector<std::string> pairs = SplitPairs(trimmed);
        
        for (const auto& pair : pairs) {
            size_t colonPos = pair.find(':');
            if (colonPos != std::string::npos) {
                std::string key = Trim(pair.substr(0, colonPos));
                std::string value = Trim(pair.substr(colonPos + 1));
                
                // 移除引号
                if (!key.empty() && key[0] == '"' && key.back() == '"') {
                    key = key.substr(1, key.size() - 2);
                }
                if (!value.empty() && value[0] == '"' && value.back() == '"') {
                    value = value.substr(1, value.size() - 2);
                }
                
                result[key] = value;
            }
        }
        
        return result;
    }
    
    static std::vector<std::string> ParseArray(const std::string& json) {
        std::vector<std::string> result;
        std::string trimmed = Trim(json);
        
        if (trimmed.empty() || trimmed[0] != '[' || trimmed.back() != ']') {
            return result;
        }
        
        trimmed = trimmed.substr(1, trimmed.size() - 2);
        std::vector<std::string> elements = SplitElements(trimmed);
        
        for (const auto& element : elements) {
            std::string trimmedElement = Trim(element);
            if (!trimmedElement.empty() && trimmedElement[0] == '"' && trimmedElement.back() == '"') {
                trimmedElement = trimmedElement.substr(1, trimmedElement.size() - 2);
            }
            result.push_back(trimmedElement);
        }
        
        return result;
    }
    
    static std::string ReadFile(const std::string& filePath) {
        FILE* file = fopen(filePath.c_str(), "r");
        if (!file) {
            return "";
        }
        
        std::stringstream buffer;
        char line[1024];
        while (fgets(line, sizeof(line), file)) {
            buffer << line;
        }
        
        fclose(file);
        
        return buffer.str();
    }
    
private:
    static std::string Trim(const std::string& str) {
        size_t start = str.find_first_not_of(" \t\n\r");
        size_t end = str.find_last_not_of(" \t\n\r");
        return (start == std::string::npos) ? "" : str.substr(start, end - start + 1);
    }
    
    static std::vector<std::string> SplitPairs(const std::string& str) {
        std::vector<std::string> result;
        std::string current;
        int braceCount = 0;
        int bracketCount = 0;
        int quoteCount = 0;
        bool inQuote = false;
        
        for (char c : str) {
            if (c == '"') {
                inQuote = !inQuote;
                quoteCount++;
            }
            
            if (!inQuote) {
                if (c == '{') braceCount++;
                else if (c == '}') braceCount--;
                else if (c == '[') bracketCount++;
                else if (c == ']') bracketCount--;
                else if (c == ',' && braceCount == 0 && bracketCount == 0) {
                    result.push_back(current);
                    current.clear();
                    continue;
                }
            }
            
            current += c;
        }
        
        if (!current.empty()) {
            result.push_back(current);
        }
        
        return result;
    }
    
    static std::vector<std::string> SplitElements(const std::string& str) {
        std::vector<std::string> result;
        std::string current;
        int braceCount = 0;
        int bracketCount = 0;
        int quoteCount = 0;
        bool inQuote = false;
        
        for (char c : str) {
            if (c == '"') {
                inQuote = !inQuote;
                quoteCount++;
            }
            
            if (!inQuote) {
                if (c == '{') braceCount++;
                else if (c == '}') braceCount--;
                else if (c == '[') bracketCount++;
                else if (c == ']') bracketCount--;
                else if (c == ',' && braceCount == 0 && bracketCount == 0) {
                    result.push_back(current);
                    current.clear();
                    continue;
                }
            }
            
            current += c;
        }
        
        if (!current.empty()) {
            result.push_back(current);
        }
        
        return result;
    }
};