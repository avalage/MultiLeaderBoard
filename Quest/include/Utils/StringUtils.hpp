#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <iostream>
#include <sstream>
#include <vector>

using namespace std;

template <typename T>
inline string to_string_wprecision(const T& a_value, const int n = 6)
{
    std::ostringstream out;
    out.precision(n);
    out << std::fixed << a_value;
    return out.str();
}

inline char asciitolower(char in) {
    if (in <= 'Z' && in >= 'A')
        return in - ('Z' - 'z');
    return in;
}

inline string toLower(string_view const value) {
    string result;
    result.resize(value.size());
    transform(value.begin(), value.end(), result.begin(), asciitolower);

    return result;
}

inline size_t utf8Length(string_view const str) {
    size_t count = 0;
    for (unsigned char byte : str) {
        if ((byte & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

inline size_t utf8ByteOffsetForChars(string_view const str, size_t maxChars) {
    size_t count = 0;
    for (size_t i = 0; i < str.size(); ++i) {
        unsigned char byte = static_cast<unsigned char>(str[i]);
        if ((byte & 0xC0) != 0x80) {
            if (count == maxChars) {
                return i;
            }
            ++count;
        }
    }
    return str.size();
}

inline float utf8CharVisualWeight(string_view const str, size_t pos, size_t& outCharBytes) {
    unsigned char b0 = static_cast<unsigned char>(str[pos]);
    if (b0 < 0x80) {
        outCharBytes = 1;
        char c = static_cast<char>(b0);
        if (c == ' ' || c == 'i' || c == 'l' || c == 'I' || c == '1' || c == '.' || c == ',' || c == '\'' || c == '!' || c == '|' || c == ':' || c == ';') {
            return 0.55f;
        }
        if (c == 'W' || c == 'M' || c == 'w' || c == 'm' || c == '@' || c == '#' || c == '%') {
            return 1.30f;
        }
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            return 1.15f;
        }
        return 0.95f;
    }
    if ((b0 & 0xE0) == 0xC0 && pos + 1 < str.size()) {
        outCharBytes = 2;
        unsigned char b1 = static_cast<unsigned char>(str[pos + 1]);
        uint32_t cp = ((b0 & 0x1Fu) << 6) | (b1 & 0x3Fu);
        // Cyrillic uppercase (А-Я, Ё)
        if ((cp >= 0x0410 && cp <= 0x042F) || cp == 0x0401) {
            return 1.32f;
        }
        return 1.15f;
    }
    if ((b0 & 0xF0) == 0xE0 && pos + 2 < str.size()) {
        outCharBytes = 3;
        return 1.65f;
    }
    if ((b0 & 0xF8) == 0xF0 && pos + 3 < str.size()) {
        outCharBytes = 4;
        return 1.85f;
    }
    outCharBytes = 1;
    return 1.0f;
}

inline float utf8VisualWidth(string_view const str) {
    float total = 0.0f;
    size_t i = 0;
    while (i < str.size()) {
        size_t step = 1;
        total += utf8CharVisualWeight(str, i, step);
        i += step;
    }
    return total;
}

inline string truncateByVisualWidth(string_view const str, float maxWidth, bool show_ellipsis = true) {
    if (utf8VisualWidth(str) <= maxWidth) {
        return std::string(str);
    }
    float limit = show_ellipsis ? std::max(2.0f, maxWidth - 1.65f) : maxWidth;
    float acc = 0.0f;
    size_t i = 0;
    size_t cutByte = 0;
    while (i < str.size()) {
        size_t step = 1;
        float w = utf8CharVisualWeight(str, i, step);
        if (acc + w > limit) {
            break;
        }
        acc += w;
        i += step;
        cutByte = i;
    }
    return show_ellipsis ? (std::string(str.substr(0, cutByte)) + "...") : std::string(str.substr(0, cutByte));
}

inline string truncate(string_view const str, size_t width, bool show_ellipsis=true)
{
    size_t charLen = utf8Length(str);
    if (charLen > width) {
        if (show_ellipsis && width > 3) {
            return std::string(str.substr(0, utf8ByteOffsetForChars(str, width - 3))) + "...";
        } else {
            return std::string(str.substr(0, utf8ByteOffsetForChars(str, width)));
        }
    }

    return std::string(str);
}

inline vector<string> split(string s, string delimiter) {
    size_t pos_start = 0, pos_end, delim_len = delimiter.length();
    string token;
    vector<string> res;

    while ((pos_end = s.find (delimiter, pos_start)) != string::npos) {
        token = s.substr (pos_start, pos_end - pos_start);
        pos_start = pos_end + delim_len;
        res.push_back(token);
    }

    res.push_back(s.substr(pos_start));
    return res;
}