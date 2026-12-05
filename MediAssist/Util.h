#pragma once
#include <iostream>
#include <string>
using namespace std;

inline string trimText(string text) {
    int start = 0;
    int end = (int)text.length() - 1;

    while (start <= end && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r' || text[start] == '\n')) {
        start++;
    }
    while (end >= start && (text[end] == ' ' || text[end] == '\t' || text[end] == '\r' || text[end] == '\n')) {
        end--;
    }
    if (start > end) {
        return "";
    }
    return text.substr(start, end - start + 1);
}

// Removes the characters we use as separators in the web protocol
inline string cleanText(string text) {
    for (int index = 0; index < (int)text.length(); index++) {
        if (text[index] == '|' || text[index] == '~' || text[index] == '\n' || text[index] == '\r') {
            text[index] = ' ';
        }
    }
    return text;
}

inline string toLowerText(string text) {
    for (int index = 0; index < (int)text.length(); index++) {
        if (text[index] >= 'A' && text[index] <= 'Z') {
            text[index] = text[index] + 32;
        }
    }
    return text;
}

// Adds a reason to a "~" separated list
inline void appendPart(string& text, const string& part) {
    if (text != "") {
        text += "~";
    }
    text += part;
}

inline int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

inline string urlDecode(string text) {
    string result = "";
    for (int index = 0; index < (int)text.length(); index++) {
        if (text[index] == '+') {
            result += ' ';
        }
        else if (text[index] == '%' && index + 2 < (int)text.length()) {
            result += (char)(hexValue(text[index + 1]) * 16 + hexValue(text[index + 2]));
            index += 2;
        }
        else {
            result += text[index];
        }
    }
    return result;
}

// Finds key=value inside a form or query string like "name=Ali&age=30"
inline string getParam(const string& data, const string& key) {
    string search = key + "=";
    size_t position = data.find(search);

    while (position != string::npos) {
        if (position == 0 || data[position - 1] == '&') {
            size_t end = data.find('&', position);
            if (end == string::npos) {
                end = data.length();
            }
            return urlDecode(data.substr(position + search.length(), end - position - search.length()));
        }
        position = data.find(search, position + 1);
    }
    return "";
}
