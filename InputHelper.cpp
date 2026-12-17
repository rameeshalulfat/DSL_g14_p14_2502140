// InputHelper.cpp
#include "../include/InputHelper.h"
#include <iostream>

std::string InputHelper::trim(const std::string& s) {
    size_t start = 0, end = s.length();
    while (start < end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) start++;
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) end--;
    return s.substr(start, end - start);
}

// Accepts an optional '-' and 1 to 9 digits. Anything else is rejected.
bool InputHelper::toInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    size_t i = 0;
    bool negative = false;
    if (s[0] == '-') { negative = true; i = 1; }
    if (i >= s.length() || s.length() - i > 9) return false;
    int value = 0;
    for (; i < s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        value = value * 10 + (s[i] - '0');
    }
    out = negative ? -value : value;
    return true;
}

bool InputHelper::readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\n";
        return false;
    }
    out = trim(line);
    return true;
}

bool InputHelper::readInt(const std::string& prompt, int min, int max, int& out) {
    while (true) {
        std::string line;
        if (!readLine(prompt, line)) return false;
        int value;
        if (line.empty()) {
            std::cout << "  ! Empty input. Please type a number from " << min << " to " << max << ".\n";
        } else if (!toInt(line, value)) {
            std::cout << "  ! \"" << line << "\" is not a whole number. Try again.\n";
        } else if (value < min || value > max) {
            std::cout << "  ! Out of range. Please type a number from " << min << " to " << max << ".\n";
        } else {
            out = value;
            return true;
        }
    }
}
