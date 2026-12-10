#include "router/params.hpp"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace sr {
namespace {

// Parser JSON minimal (objek/array/string/angka/bool/null) cukup untuk file parameter.
struct JsonValue {
    enum class Type { Null, Bool, Number, String, Array, Object };
    Type type = Type::Null;
    bool boolean = false;
    double number = 0.0;
    std::string string;
    std::vector<JsonValue> array;
    std::vector<std::pair<std::string, JsonValue>> object;

    const JsonValue* find(const std::string& key) const {
        if (type != Type::Object) return nullptr;
        for (const auto& kv : object)
            if (kv.first == key) return &kv.second;
        return nullptr;
    }
};

class Parser {
public:
    explicit Parser(const std::string& text) : s_(text) {}

    bool parse(JsonValue& out, std::string& err) {
        skipWs();
        if (!parseValue(out, err)) return false;
        skipWs();
        if (pos_ != s_.size()) {
            err = "karakter tak terduga pada posisi " + std::to_string(pos_);
            return false;
        }
        return true;
    }

private:
    const std::string& s_;
    size_t pos_ = 0;

    void skipWs() {
        while (pos_ < s_.size()) {
            char c = s_[pos_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') ++pos_;
            else break;
        }
    }

    bool parseValue(JsonValue& v, std::string& err) {
        skipWs();
        if (pos_ >= s_.size()) { err = "JSON tidak lengkap"; return false; }
        char c = s_[pos_];
        if (c == '{') return parseObject(v, err);
        if (c == '[') return parseArray(v, err);
        if (c == '"') {
            v.type = JsonValue::Type::String;
            return parseString(v.string, err);
        }
        if (c == 't' || c == 'f') return parseBool(v, err);
        if (c == 'n') return parseNull(v, err);
        if (c == '-' || (c >= '0' && c <= '9')) return parseNumber(v, err);
        err = std::string("karakter tak terduga '") + c + "' pada posisi " + std::to_string(pos_);
        return false;
    }

    bool parseObject(JsonValue& v, std::string& err) {
        v.type = JsonValue::Type::Object;
        ++pos_; // '{'
        skipWs();
        if (pos_ < s_.size() && s_[pos_] == '}') { ++pos_; return true; }
        while (true) {
            skipWs();
            if (pos_ >= s_.size() || s_[pos_] != '"') {
                err = "nama kunci objek harus string pada posisi " + std::to_string(pos_);
                return false;
            }
            std::string key;
            if (!parseString(key, err)) return false;
            skipWs();
            if (pos_ >= s_.size() || s_[pos_] != ':') {
                err = "kunci '" + key + "' tidak diikuti ':'";
                return false;
            }
            ++pos_;
            JsonValue val;
            if (!parseValue(val, err)) return false;
            v.object.emplace_back(std::move(key), std::move(val));
            skipWs();
            if (pos_ >= s_.size()) { err = "objek JSON tidak ditutup '}'"; return false; }
            if (s_[pos_] == ',') { ++pos_; continue; }
            if (s_[pos_] == '}') { ++pos_; return true; }
            err = "objek JSON harus dipisah ',' atau ditutup '}'";
            return false;
        }
    }

    bool parseArray(JsonValue& v, std::string& err) {
        v.type = JsonValue::Type::Array;
        ++pos_; // '['
        skipWs();
        if (pos_ < s_.size() && s_[pos_] == ']') { ++pos_; return true; }
        while (true) {
            JsonValue val;
            if (!parseValue(val, err)) return false;
            v.array.push_back(std::move(val));
            skipWs();
            if (pos_ >= s_.size()) { err = "array JSON tidak ditutup ']'"; return false; }
            if (s_[pos_] == ',') { ++pos_; continue; }
            if (s_[pos_] == ']') { ++pos_; return true; }
            err = "array JSON harus dipisah ',' atau ditutup ']'";
            return false;
        }
    }

    static int hexDigit(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }

    static void appendUtf8(std::string& out, unsigned cp) {
        if (cp <= 0x7F) {
            out.push_back((char)cp);
        } else if (cp <= 0x7FF) {
            out.push_back((char)(0xC0 | (cp >> 6)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else {
            out.push_back((char)(0xE0 | (cp >> 12)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        }
    }

    bool parseString(std::string& out, std::string& err) {
        ++pos_; // '"'
        out.clear();
        while (pos_ < s_.size()) {
            char c = s_[pos_++];
            if (c == '"') return true;
            if (c != '\\') {
                out.push_back(c);
                continue;
            }
            if (pos_ >= s_.size()) { err = "escape string tidak lengkap"; return false; }
            char e = s_[pos_++];
            switch (e) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    if (pos_ + 4 > s_.size()) { err = "escape \\u tidak lengkap"; return false; }
                    unsigned cp = 0;
                    for (int i = 0; i < 4; ++i) {
                        int h = hexDigit(s_[pos_++]);
                        if (h < 0) { err = "escape \\u tidak valid"; return false; }
                        cp = (cp << 4) | (unsigned)h;
                    }
                    appendUtf8(out, cp);
                    break;
                }
                default:
                    err = std::string("escape tidak dikenal '\\") + e + "'";
                    return false;
            }
        }
        err = "string JSON tidak ditutup '\"'";
        return false;
    }

    bool parseBool(JsonValue& v, std::string& err) {
        if (s_.compare(pos_, 4, "true") == 0) {
            v.type = JsonValue::Type::Bool;
            v.boolean = true;
            pos_ += 4;
            return true;
        }
        if (s_.compare(pos_, 5, "false") == 0) {
            v.type = JsonValue::Type::Bool;
            v.boolean = false;
            pos_ += 5;
            return true;
        }
        err = "literal bool tidak valid pada posisi " + std::to_string(pos_);
        return false;
    }

    bool parseNull(JsonValue& v, std::string& err) {
        if (s_.compare(pos_, 4, "null") == 0) {
            v.type = JsonValue::Type::Null;
            pos_ += 4;
            return true;
        }
        err = "literal null tidak valid pada posisi " + std::to_string(pos_);
        return false;
    }

    bool parseNumber(JsonValue& v, std::string& err) {
        const char* start = s_.c_str() + pos_;
        char* end = nullptr;
        double d = std::strtod(start, &end);
        if (end == start) {
            err = "angka tidak valid pada posisi " + std::to_string(pos_);
            return false;
        }
        if (!std::isfinite(d)) {
            err = "angka tidak hingga pada posisi " + std::to_string(pos_);
            return false;
        }
        pos_ += (size_t)(end - start);
        v.type = JsonValue::Type::Number;
        v.number = d;
        return true;
    }
};

} // namespace

RouterParams loadParams(const std::string& jsonPath, std::string* err) {
    auto fail = [&](const std::string& msg) {
        if (err) *err = msg;
        return RouterParams{};
    };

    std::ifstream f(jsonPath);
    if (!f) return fail("tidak bisa membuka file params: " + jsonPath);
    std::ostringstream buf;
    buf << f.rdbuf();
    const std::string text = buf.str();

    JsonValue root;
    Parser parser(text);
    std::string perr;
    if (!parser.parse(root, perr))
        return fail("JSON tidak valid di " + jsonPath + ": " + perr);
    if (root.type != JsonValue::Type::Object)
        return fail("root JSON di " + jsonPath + " harus objek");

    const JsonValue* obj = root.find("params");
    if (obj) {
        if (obj->type != JsonValue::Type::Object)
            return fail("\"params\" di " + jsonPath + " harus objek");
    } else {
        obj = &root;
    }

    RouterParams p;
    std::string emsg;

    auto number = [&](const char* key, float& dst) -> bool {
        const JsonValue* v = obj->find(key);
        if (!v) return true;
        if (v->type != JsonValue::Type::Number) {
            emsg = std::string("kunci '") + key + "' harus angka";
            return false;
        }
        dst = (float)v->number;
        return true;
    };

    if (const JsonValue* v = obj->find("maxIter")) {
        if (v->type != JsonValue::Type::Number) return fail("kunci 'maxIter' harus angka");
        const int iv = (int)std::llround(v->number);
        if (std::fabs(v->number - (double)iv) > 1e-9 || iv <= 0)
            return fail("kunci 'maxIter' harus bilangan bulat > 0");
        p.maxIter = iv;
    }
    if (!number("viaCost", p.viaCost) ||
        !number("bendCost", p.bendCost) ||
        !number("histInc", p.histInc) ||
        !number("presInit", p.presInit) ||
        !number("presMult", p.presMult))
        return fail(emsg);

    if (const JsonValue* v = obj->find("order")) {
        if (v->type != JsonValue::Type::String)
            return fail("kunci 'order' harus string");
        if (v->string == "hpwl_desc") p.order = NetOrder::HpwlDesc;
        else if (v->string == "hpwl_asc") p.order = NetOrder::HpwlAsc;
        else if (v->string == "random") p.order = NetOrder::WeightedRandom;
        else return fail("nilai 'order' tidak dikenal: " + v->string);
    }

    if (const JsonValue* v = obj->find("orderSeed")) {
        if (v->type != JsonValue::Type::Number)
            return fail("kunci 'orderSeed' harus angka");
        if (v->number < 0 || std::fabs(v->number - std::floor(v->number)) > 1e-9)
            return fail("kunci 'orderSeed' harus bilangan bulat >= 0");
        p.orderSeed = (unsigned)std::llround(v->number);
    }

    if (err) err->clear();
    return p;
}

} // namespace sr
