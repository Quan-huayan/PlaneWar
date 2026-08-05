module;


export module Framework.Tools.StringUtils;

import std;

/// <summary>
/// 字符串工具类，提供各种字符串处理功能
/// </summary>
export namespace StringUtils {
    /// <summary>
    /// 字符串转整数
    /// </summary>
    /// <param name="str">字符串</param>
    /// <param name="defaultValue">默认值</param>
    /// <returns>转换后的整数</returns>
    export inline int ToInt(const std::string& str, int defaultValue = 0) {
        try {
            return std::stoi(str);
        } catch (...) {
            return defaultValue;
        }
    }
    
    /// <summary>
    /// 字符串转浮点数
    /// </summary>
    /// <param name="str">字符串</param>
    /// <param name="defaultValue">默认值</param>
    /// <returns>转换后的浮点数</returns>
    export inline float ToFloat(const std::string& str, float defaultValue = 0.0f) {
        try {
            return std::stof(str);
        } catch (...) {
            return defaultValue;
        }
    }
    
    /// <summary>
    /// 字符串转布尔值
    /// </summary>
    /// <param name="str">字符串</param>
    /// <param name="defaultValue">默认值</param>
    /// <returns>转换后的布尔值</returns>
    export inline bool ToBool(const std::string& str, bool defaultValue = false) {
        std::string lowerStr = str;
        std::transform(lowerStr.begin(), lowerStr.end(), lowerStr.begin(), [](unsigned char c) { return std::tolower(c); });
        
        if (lowerStr == "true" || lowerStr == "1" || lowerStr == "yes" || lowerStr == "y") {
            return true;
        } else if (lowerStr == "false" || lowerStr == "0" || lowerStr == "no" || lowerStr == "n") {
            return false;
        } else {
            return defaultValue;
        }
    }
    
    /// <summary>
    /// 整数转字符串
    /// </summary>
    /// <param name="value">整数值</param>
    /// <returns>转换后的字符串</returns>
    export inline std::string ToString(int value) {
        return std::to_string(value);
    }
    
    /// <summary>
    /// 浮点数转字符串
    /// </summary>
    /// <param name="value">浮点数值</param>
    /// <param name="precision">精度</param>
    /// <returns>转换后的字符串</returns>
    export inline std::string ToString(float value, int precision = 2) {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(precision) << value;
        return ss.str();
    }
    
    /// <summary>
    /// 布尔值转字符串
    /// </summary>
    /// <param name="value">布尔值</param>
    /// <returns>转换后的字符串</returns>
    export inline std::string ToString(bool value) {
        return value ? "true" : "false";
    }
    
    /// <summary>
    /// 字符串分割
    /// </summary>
    /// <param name="str">字符串</param>
    /// <param name="delimiter">分隔符</param>
    /// <returns>分割后的字符串向量</returns>
    export inline std::vector<std::string> Split(const std::string& str, char delimiter) {
        std::vector<std::string> tokens;
        std::string token;
        std::istringstream tokenStream(str);
        
        while (std::getline(tokenStream, token, delimiter)) {
            tokens.push_back(token);
        }
        
        return tokens;
    }
    
    /// <summary>
    /// 字符串连接
    /// </summary>
    /// <param name="strings">字符串向量</param>
    /// <param name="delimiter">分隔符</param>
    /// <returns>连接后的字符串</returns>
    export inline std::string Join(const std::vector<std::string>& strings, const std::string& delimiter) {
        if (strings.empty()) {
            return "";
        }
        
        std::string result = strings[0];
        for (size_t i = 1; i < strings.size(); ++i) {
            result += delimiter + strings[i];
        }
        
        return result;
    }
    
    /// <summary>
    /// 字符串 trim
    /// </summary>
    /// <param name="str">字符串</param>
    /// <returns>trim后的字符串</returns>
    export inline std::string Trim(const std::string& str) {
        size_t start = str.find_first_not_of(" \t\n\r");
        if (start == std::string::npos) {
            return "";
        }
        
        size_t end = str.find_last_not_of(" \t\n\r");
        return str.substr(start, end - start + 1);
    }
    
    /// <summary>
    /// 字符串转小写
    /// </summary>
    /// <param name="str">字符串</param>
    /// <returns>小写字符串</returns>
    export inline std::string ToLower(const std::string& str) {
        std::string result = str;
        std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return std::tolower(c); });
        return result;
    }
    
    /// <summary>
    /// 字符串转大写
    /// </summary>
    /// <param name="str">字符串</param>
    /// <returns>大写字符串</returns>
    export inline std::string ToUpper(const std::string& str) {
        std::string result = str;
        std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return std::toupper(c); });
        return result;
    }
    
    /// <summary>
    /// 字符串替换
    /// </summary>
    /// <param name="str">字符串</param>
    /// <param name="oldValue">旧值</param>
    /// <param name="newValue">新值</param>
    /// <returns>替换后的字符串</returns>
    export inline std::string Replace(const std::string& str, const std::string& oldValue, const std::string& newValue) {
        std::string result = str;
        size_t pos = 0;
        
        while ((pos = result.find(oldValue, pos)) != std::string::npos) {
            result.replace(pos, oldValue.length(), newValue);
            pos += newValue.length();
        }
        
        return result;
    }
    
    /// <summary>
    /// 字符串是否包含子串
    /// </summary>
    /// <param name="str">字符串</param>
    /// <param name="substr">子串</param>
    /// <returns>是否包含</returns>
    export inline bool Contains(const std::string& str, const std::string& substr) {
        return str.find(substr) != std::string::npos;
    }
    
    /// <summary>
    /// 字符串是否以子串开头
    /// </summary>
    /// <param name="str">字符串</param>
    /// <param name="prefix">前缀</param>
    /// <returns>是否以子串开头</returns>
    export inline bool StartsWith(const std::string& str, const std::string& prefix) {
        return str.substr(0, prefix.length()) == prefix;
    }
    
    /// <summary>
    /// 字符串是否以子串结尾
    /// </summary>
    /// <param name="str">字符串</param>
    /// <param name="suffix">后缀</param>
    /// <returns>是否以子串结尾</returns>
    export inline bool EndsWith(const std::string& str, const std::string& suffix) {
        if (suffix.length() > str.length()) {
            return false;
        }
        
        return str.substr(str.length() - suffix.length()) == suffix;
    }
}
