// PuzzleStore.h
// Keeps every Sudoku puzzle in a growable array and indexes it with two
// hash tables: puzzle ID -> array index, and grid text -> array index.
// Saves to and loads from a text file so the data survives a restart.
#ifndef PUZZLESTORE_H
#define PUZZLESTORE_H

#include <string>
#include "HashTable.h"

// Status of a puzzle after it has been checked.
const int STATUS_NOT_CHECKED = 0;
const int STATUS_UNIQUE = 1;    // exactly one solution
const int STATUS_MULTIPLE = 2;  // more than one solution
const int STATUS_NONE = 3;      // no solution

struct PuzzleRecord {
    std::string id;
    std::string grid;      // 81 chars, '0' = empty
    int status;
    std::string solution;  // 81 chars or empty
    PuzzleRecord() : id(""), grid(""), status(STATUS_NOT_CHECKED), solution("") {}
};

// Results of add()
const int ADD_OK = 0;
const int ADD_DUPLICATE_ID = 1;
const int ADD_DUPLICATE_GRID = 2;
const int ADD_BAD_ID = 3;
const int ADD_BAD_GRID = 4;

class PuzzleStore {
private:
    PuzzleRecord* records;
    int count;
    int capacity;
    HashTable<int> idIndex;    // id   -> position in records
    HashTable<int> gridIndex;  // grid -> position in records
    int nextAutoId;

    void grow();

public:
    PuzzleStore();
    ~PuzzleStore();

    PuzzleStore(const PuzzleStore&) = delete;
    PuzzleStore& operator=(const PuzzleStore&) = delete;

    int add(const std::string& id, const std::string& grid, int status, const std::string& solution);
    bool remove(const std::string& id);
    PuzzleRecord* findById(const std::string& id);
    PuzzleRecord* findByGrid(const std::string& grid);
    PuzzleRecord* at(int i);
    int size() const { return count; }
    void clear();

    // Each line: "GRID" or "ID GRID" or "ID GRID STATUS SOLUTION".
    // Lines starting with '#' are comments. Returns how many were added.
    int loadFile(const std::string& path, int& skipped, bool& opened);
    bool saveFile(const std::string& path) const;

    // Turns '.', '_' or '0' into '0'. Returns false (with a reason) if the
    // text is not exactly 81 digits / blanks.
    static bool normalizeGrid(std::string& grid, std::string& error);
    static bool validId(const std::string& id);
    static const char* statusName(int status);
    std::string makeAutoId();
};

#endif
