// InputHelper.h
// Safe keyboard input. Every read goes through getline, so letters instead
// of numbers, empty lines or end of input never crash the program.
#ifndef INPUTHELPER_H
#define INPUTHELPER_H

#include <string>

class InputHelper {
public:
    // Reads one line (trimmed). Returns false only if input has ended.
    static bool readLine(const std::string& prompt, std::string& out);

    // Keeps asking until a whole number in [min, max] is typed.
    // Returns false only if input has ended.
    static bool readInt(const std::string& prompt, int min, int max, int& out);

    static std::string trim(const std::string& s);
    static bool toInt(const std::string& s, int& out);
};

#endif
