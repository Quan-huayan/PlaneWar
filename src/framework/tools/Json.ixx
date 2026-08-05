// Json.ixx — 完整 JSON 值树（解析/生成），Framework 层通用序列化格式
// 用途：组件 Serialize/Deserialize 的载体、Prefab/Scene 内容配置、未来存档导出
// 无 fstream（MSVC preview + import std + /ZW:nostdlib 下 fstream 读取崩溃，见 docs/fstream bug.md）
//
// MSVC 14.52 模块怪癖实测（与文档 C7602/栈溢出同类）：
//   - 导出类内嵌套 struct 解析报错 → 实现并入导出类内（类内定义是项目已验证形态）
//   - 递归 std::variant 值树在导出类内不可用 → pimpl
//   - namespace 级导出函数 / 类外定义成员返回本模块导出类 → 类型不可见
//   → 全部实现（解析器/生成器）作为 JsonValue 的类内定义成员
module;

export module Framework.Json;

import std;

namespace Json
{

// ==================== 前置声明 ====================

export enum class JsonValueType { Null, Bool, Number, String, Array, Object };

export class JsonValue;

// 值树实现（命名空间级，不导出；vector<JsonValue> 递归合法）
struct JsonValueImpl {
    JsonValueType type = JsonValueType::Null;
    bool boolValue = false;
    double numberValue = 0.0;
    std::string stringValue;
    std::vector<JsonValue> arrayValue;
    std::vector<std::pair<std::string, JsonValue>> objectValue;
};

// ==================== JsonValue：值树 + 解析/生成（全部类内定义） ====================

// 生成器辅助（声明；定义在 JsonValue 之后）
inline void AppendUtf8(std::string& out, std::uint32_t cp);
inline void StringifyString(const std::string& s, std::string& out);
inline void StringifyValue(const JsonValue& v, std::string& out);

export class JsonValue {
public:
    JsonValue() : impl_(std::make_shared<JsonValueImpl>()) {}

    // 解析入口：完整 JSON 语法；失败返回 null 值
    static JsonValue Parse(const std::string& text) {
        JsonValue p;
        p.textPtr_ = &text;
        p.pos_ = 0;
        p.failed_ = false;
        JsonValue value = p.ParseValue();
        if (p.failed_) return {};
        p.SkipWhitespace();
        if (p.pos_ != text.size()) return {};
        return value;
    }

    // 生成入口：紧凑 JSON（对象保序输出）
    static std::string Stringify(const JsonValue& value) {
        std::string out;
        StringifyValue(value, out);
        return out;
    }

    // 工厂（供组件 Serialize 构造输出）
    static JsonValue MakeBool(bool value) {
        JsonValue v;
        v.impl_->type = JsonValueType::Bool;
        v.impl_->boolValue = value;
        return v;
    }
    static JsonValue MakeNumber(double value) {
        JsonValue v;
        v.impl_->type = JsonValueType::Number;
        v.impl_->numberValue = value;
        return v;
    }
    static JsonValue MakeString(std::string value) {
        JsonValue v;
        v.impl_->type = JsonValueType::String;
        v.impl_->stringValue = std::move(value);
        return v;
    }
    static JsonValue MakeArray() {
        JsonValue v;
        v.impl_->type = JsonValueType::Array;
        return v;
    }
    static JsonValue MakeObject() {
        JsonValue v;
        v.impl_->type = JsonValueType::Object;
        return v;
    }

    JsonValueType GetType() const { return impl_->type; }
    bool IsNull() const { return impl_->type == JsonValueType::Null; }
    bool IsBool() const { return impl_->type == JsonValueType::Bool; }
    bool IsNumber() const { return impl_->type == JsonValueType::Number; }
    bool IsString() const { return impl_->type == JsonValueType::String; }
    bool IsArray() const { return impl_->type == JsonValueType::Array; }
    bool IsObject() const { return impl_->type == JsonValueType::Object; }

    // 类型不符时返回安全默认值（不抛）
    bool AsBool() const { return IsBool() ? impl_->boolValue : false; }
    double AsNumber() const { return IsNumber() ? impl_->numberValue : 0.0; }
    const std::string& AsString() const {
        static const std::string empty;
        return IsString() ? impl_->stringValue : empty;
    }

    // 数组访问（越界/类型不符 → 静态 null 值引用）
    size_t Size() const {
        if (IsArray()) return impl_->arrayValue.size();
        if (IsObject()) return impl_->objectValue.size();
        return 0;
    }
    const JsonValue& Get(size_t index) const {
        static const JsonValue s_null;
        if (IsArray() && index < impl_->arrayValue.size()) return impl_->arrayValue[index];
        return s_null;
    }
    // 对象访问（缺键/类型不符 → 静态 null 值引用）
    const JsonValue& Get(const std::string& key) const {
        static const JsonValue s_null;
        if (IsObject()) {
            for (auto const& [k, v] : impl_->objectValue) {
                if (k == key) return v;
            }
        }
        return s_null;
    }
    const JsonValue& operator[](const std::string& key) const { return Get(key); }

    // 容错访问（缺键/类型不符 → 返回 fallback；Prefab 反序列化省略非必需字段时保留组件默认值）
    float GetNumberOr(const std::string& key, float fallback) const {
        auto& v = Get(key);
        return v.IsNumber() ? static_cast<float>(v.AsNumber()) : fallback;
    }
    bool GetBoolOr(const std::string& key, bool fallback) const {
        auto& v = Get(key);
        return v.IsBool() ? v.AsBool() : fallback;
    }
    const std::string& GetStringOr(const std::string& key, const std::string& fallback) const {
        auto& v = Get(key);
        return v.IsString() ? v.AsString() : fallback;
    }

    // 构造（供组件 Serialize 填充；类型不符时宽容转换；写时复制保持值语义）
    void EnsureUnique() {
        if (impl_.use_count() > 1) impl_ = std::make_shared<JsonValueImpl>(*impl_);
    }
    void PushBack(JsonValue value) {
        if (!IsArray()) { EnsureUnique(); impl_->type = JsonValueType::Array; impl_->arrayValue.clear(); }
        EnsureUnique();
        impl_->arrayValue.push_back(std::move(value));
    }
    void Set(const std::string& key, JsonValue value) {
        if (!IsObject()) { EnsureUnique(); impl_->type = JsonValueType::Object; impl_->objectValue.clear(); }
        EnsureUnique();
        for (auto& [k, v] : impl_->objectValue) {
            if (k == key) { v = std::move(value); return; }
        }
        impl_->objectValue.emplace_back(key, std::move(value));
    }
    // 对象键值遍历（Stringify/调试用；键保序）
    template<typename Fn>
    void ForEachObject(Fn fn) const {
        if (IsObject()) {
            for (auto const& [k, v] : impl_->objectValue) {
                fn(k, v);
            }
        }
    }

private:
    // ============ 解析器（Parse 内部使用；实例状态作解析上下文） ============
    const std::string* textPtr_ = nullptr;
    size_t pos_ = 0;
    bool failed_ = false;

    void SkipWhitespace() {
        while (pos_ < textPtr_->size() && ((*textPtr_)[pos_] == ' ' || (*textPtr_)[pos_] == '\t' || (*textPtr_)[pos_] == '\n' || (*textPtr_)[pos_] == '\r')) {
            ++pos_;
        }
    }
    bool Consume(char c) {
        SkipWhitespace();
        if (pos_ < textPtr_->size() && (*textPtr_)[pos_] == c) { ++pos_; return true; }
        return false;
    }
    char Peek() {
        SkipWhitespace();
        return pos_ < textPtr_->size() ? (*textPtr_)[pos_] : '\0';
    }

    JsonValue ParseValue() {
        char c = Peek();
        if (c == '{') return ParseObject();
        if (c == '[') return ParseArray();
        if (c == '"') return ParseString();
        if (c == 't' || c == 'f' || c == 'n') return ParseLiteral();
        if (c == '-' || (c >= '0' && c <= '9')) return ParseNumber();
        failed_ = true;
        return {};
    }

    JsonValue ParseObject() {
        if (!Consume('{')) { failed_ = true; return {}; }
        JsonValue obj = MakeObject();
        SkipWhitespace();
        if (Consume('}')) return obj;
        while (true) {
            JsonValue key = ParseString();
            if (failed_) return {};
            if (!Consume(':')) { failed_ = true; return {}; }
            JsonValue value = ParseValue();
            if (failed_) return {};
            obj.Set(key.AsString(), std::move(value));
            SkipWhitespace();
            if (Consume('}')) return obj;
            if (!Consume(',')) { failed_ = true; return {}; }
        }
    }

    JsonValue ParseArray() {
        if (!Consume('[')) { failed_ = true; return {}; }
        JsonValue arr = MakeArray();
        SkipWhitespace();
        if (Consume(']')) return arr;
        while (true) {
            JsonValue value = ParseValue();
            if (failed_) return {};
            arr.PushBack(std::move(value));
            SkipWhitespace();
            if (Consume(']')) return arr;
            if (!Consume(',')) { failed_ = true; return {}; }
        }
    }

    JsonValue ParseString() {
        if (!Consume('"')) { failed_ = true; return {}; }
        std::string out;
        while (pos_ < textPtr_->size()) {
            char c = (*textPtr_)[pos_++];
            if (c == '"') return MakeString(std::move(out));
            if (c == '\\') {
                if (pos_ >= textPtr_->size()) break;
                char e = (*textPtr_)[pos_++];
                switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    std::uint32_t cp = ParseHex4();
                    if (failed_) return {};
                    // 代理对组合
                    if (cp >= 0xD800 && cp <= 0xDBFF && pos_ + 6 <= textPtr_->size() && (*textPtr_)[pos_] == '\\' && (*textPtr_)[pos_ + 1] == 'u') {
                        pos_ += 2;
                        std::uint32_t low = ParseHex4();
                        if (failed_) return {};
                        if (low >= 0xDC00 && low <= 0xDFFF) {
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                        }
                    }
                    AppendUtf8(out, cp);
                    break;
                }
                default: failed_ = true; return {};
                }
            } else {
                out += c;
            }
        }
        failed_ = true;
        return {};
    }

    std::uint32_t ParseHex4() {
        if (pos_ + 4 > textPtr_->size()) { failed_ = true; return 0; }
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) {
            char c = (*textPtr_)[pos_++];
            value <<= 4;
            if (c >= '0' && c <= '9') value |= (std::uint32_t)(c - '0');
            else if (c >= 'a' && c <= 'f') value |= (std::uint32_t)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') value |= (std::uint32_t)(c - 'A' + 10);
            else { failed_ = true; return 0; }
        }
        return value;
    }

    JsonValue ParseNumber() {
        size_t start = pos_;
        if (pos_ < textPtr_->size() && (*textPtr_)[pos_] == '-') ++pos_;
        while (pos_ < textPtr_->size() && (*textPtr_)[pos_] >= '0' && (*textPtr_)[pos_] <= '9') ++pos_;
        if (pos_ < textPtr_->size() && (*textPtr_)[pos_] == '.') {
            ++pos_;
            while (pos_ < textPtr_->size() && (*textPtr_)[pos_] >= '0' && (*textPtr_)[pos_] <= '9') ++pos_;
        }
        if (pos_ < textPtr_->size() && ((*textPtr_)[pos_] == 'e' || (*textPtr_)[pos_] == 'E')) {
            ++pos_;
            if (pos_ < textPtr_->size() && ((*textPtr_)[pos_] == '+' || (*textPtr_)[pos_] == '-')) ++pos_;
            while (pos_ < textPtr_->size() && (*textPtr_)[pos_] >= '0' && (*textPtr_)[pos_] <= '9') ++pos_;
        }
        if (start == pos_) { failed_ = true; return {}; }
        // 手写数字转换（避免 strtod 的 C 库符号依赖）
        std::string token = textPtr_->substr(start, pos_ - start);
        double value = 0.0;
        size_t i = 0;
        bool negative = false;
        if (i < token.size() && token[i] == '-') { negative = true; ++i; }
        while (i < token.size() && token[i] >= '0' && token[i] <= '9') {
            value = value * 10.0 + (token[i] - '0');
            ++i;
        }
        if (i < token.size() && token[i] == '.') {
            ++i;
            double frac = 0.1;
            while (i < token.size() && token[i] >= '0' && token[i] <= '9') {
                value += (token[i] - '0') * frac;
                frac *= 0.1;
                ++i;
            }
        }
        if (i < token.size() && (token[i] == 'e' || token[i] == 'E')) {
            ++i;
            bool expNegative = false;
            if (i < token.size() && (token[i] == '+' || token[i] == '-')) {
                expNegative = token[i] == '-';
                ++i;
            }
            int exp = 0;
            while (i < token.size() && token[i] >= '0' && token[i] <= '9') {
                exp = exp * 10 + (token[i] - '0');
                ++i;
            }
            if (expNegative) exp = -exp;
            value *= std::pow(10.0, exp);
        }
        if (negative) value = -value;
        return MakeNumber(value);
    }

    JsonValue ParseLiteral() {
        if (textPtr_->compare(pos_, 4, "true") == 0) { pos_ += 4; return MakeBool(true); }
        if (textPtr_->compare(pos_, 5, "false") == 0) { pos_ += 5; return MakeBool(false); }
        if (textPtr_->compare(pos_, 4, "null") == 0) { pos_ += 4; return {}; }
        failed_ = true;
        return {};
    }

    std::shared_ptr<JsonValueImpl> impl_;
};

// ==================== 生成器定义（JsonValue 完整后） ====================

inline void AppendUtf8(std::string& out, std::uint32_t cp) {
    if (cp < 0x80) {
        out += (char)cp;
    } else if (cp < 0x800) {
        out += (char)(0xC0 | (cp >> 6));
        out += (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += (char)(0xE0 | (cp >> 12));
        out += (char)(0x80 | ((cp >> 6) & 0x3F));
        out += (char)(0x80 | (cp & 0x3F));
    } else {
        out += (char)(0xF0 | (cp >> 18));
        out += (char)(0x80 | ((cp >> 12) & 0x3F));
        out += (char)(0x80 | ((cp >> 6) & 0x3F));
        out += (char)(0x80 | (cp & 0x3F));
    }
}

inline void StringifyString(const std::string& s, std::string& out) {
    out += '"';
    for (char c : s) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if ((unsigned char)c < 0x20) {
                char buf[8];
                std::snprintf(buf, sizeof(buf), "\\u%04x", (unsigned char)c);
                out += buf;
            } else {
                out += c;
            }
        }
    }
    out += '"';
}

inline void StringifyValue(const JsonValue& v, std::string& out) {
    switch (v.GetType()) {
    case JsonValueType::Null: out += "null"; break;
    case JsonValueType::Bool: out += v.AsBool() ? "true" : "false"; break;
    case JsonValueType::Number: {
        char buffer[64];
        auto result = std::to_chars(buffer, buffer + sizeof(buffer), v.AsNumber());
        if (result.ec == std::errc()) out.append(buffer, result.ptr);
        else out += "0";
        break;
    }
    case JsonValueType::String: StringifyString(v.AsString(), out); break;
    case JsonValueType::Array: {
        out += '[';
        for (size_t i = 0; i < v.Size(); ++i) {
            if (i > 0) out += ',';
            StringifyValue(v.Get(i), out);
        }
        out += ']';
        break;
    }
    case JsonValueType::Object: {
        out += '{';
        bool first = true;
        v.ForEachObject([&](const std::string& key, const JsonValue& val) {
            if (!first) out += ',';
            first = false;
            StringifyString(key, out);
            out += ':';
            StringifyValue(val, out);
        });
        out += '}';
        break;
    }
    }
}

} // namespace Json
