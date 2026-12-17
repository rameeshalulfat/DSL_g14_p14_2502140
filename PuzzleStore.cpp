// PuzzleStore.cpp
#include "../include/PuzzleStore.h"
#include <fstream>
#include <cstdlib>

PuzzleStore::PuzzleStore() : idIndex(2003), gridIndex(2003) {
    capacity = 16;
    count = 0;
    records = new PuzzleRecord[capacity];
    nextAutoId = 1;
}

PuzzleStore::~PuzzleStore() {
    delete[] records;  // the hash tables free themselves in their destructors
}

// Doubles the array when it is full. Amortised O(1) per add.
void PuzzleStore::grow() {
    int newCapacity = capacity * 2;
    PuzzleRecord* bigger = new PuzzleRecord[newCapacity];
    for (int i = 0; i < count; i++) bigger[i] = records[i];
    delete[] records;
    records = bigger;
    capacity = newCapacity;
}

bool PuzzleStore::normalizeGrid(std::string& grid, std::string& error) {
    if (grid.length() != 81) {
        error = "a grid must have exactly 81 characters (it has " + std::to_string(grid.length()) + ")";
        return false;
    }
    for (int i = 0; i < 81; i++) {
        char ch = grid[i];
        if (ch == '.' || ch == '_') grid[i] = '0';
        else if (ch < '0' || ch > '9') {
            error = std::string("invalid character '") + ch + "' at position " + std::to_string(i + 1);
            return false;
        }
    }
    return true;
}

bool PuzzleStore::validId(const std::string& id) {
    if (id.empty() || id.length() > 20) return false;
    for (size_t i = 0; i < id.length(); i++) {
        char ch = id[i];
        bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                  (ch >= '0' && ch <= '9') || ch == '_' || ch == '-';
        if (!ok) return false;
    }
    return true;
}

const char* PuzzleStore::statusName(int status) {
    switch (status) {
        case STATUS_UNIQUE: return "UNIQUE (1 solution)";
        case STATUS_MULTIPLE: return "MULTIPLE solutions";
        case STATUS_NONE: return "NO solution";
        default: return "not checked yet";
    }
}

std::string PuzzleStore::makeAutoId() {
    while (true) {
        std::string num = std::to_string(nextAutoId++);
        while (num.length() < 4) num = "0" + num;
        std::string id = "U" + num;
        if (!idIndex.contains(id)) return id;
    }
}

// Average O(1): two hash lookups + one array append.
int PuzzleStore::add(const std::string& id, const std::string& gridIn, int status, const std::string& solution) {
    if (!validId(id)) return ADD_BAD_ID;
    std::string grid = gridIn, error;
    if (!normalizeGrid(grid, error)) return ADD_BAD_GRID;
    if (idIndex.contains(id)) return ADD_DUPLICATE_ID;
    if (gridIndex.contains(grid)) return ADD_DUPLICATE_GRID;

    if (count == capacity) grow();
    records[count].id = id;
    records[count].grid = grid;
    records[count].status = (status >= 0 && status <= 3) ? status : STATUS_NOT_CHECKED;
    records[count].solution = (solution.length() == 81) ? solution : "";
    idIndex.insert(id, count);
    gridIndex.insert(grid, count);
    count++;
    return ADD_OK;
}

// Average O(1): the last record is moved into the hole, and its index updated.
bool PuzzleStore::remove(const std::string& id) {
    int pos;
    if (!idIndex.find(id, pos)) return false;
    idIndex.remove(id);
    gridIndex.remove(records[pos].grid);
    int last = count - 1;
    if (pos != last) {
        records[pos] = records[last];
        idIndex.update(records[pos].id, pos);
        gridIndex.update(records[pos].grid, pos);
    }
    records[last] = PuzzleRecord();
    count--;
    return true;
}

PuzzleRecord* PuzzleStore::findById(const std::string& id) {
    int pos;
    if (!idIndex.find(id, pos)) return nullptr;
    return &records[pos];
}

PuzzleRecord* PuzzleStore::findByGrid(const std::string& grid) {
    int pos;
    if (!gridIndex.find(grid, pos)) return nullptr;
    return &records[pos];
}

PuzzleRecord* PuzzleStore::at(int i) {
    if (i < 0 || i >= count) return nullptr;
    return &records[i];
}

void PuzzleStore::clear() {
    delete[] records;
    capacity = 16;
    count = 0;
    records = new PuzzleRecord[capacity];
    idIndex.clear();
    gridIndex.clear();
}

// Splits a line into at most 4 words separated by spaces or tabs.
static int splitWords(const std::string& line, std::string words[4]) {
    int n = 0;
    size_t i = 0;
    while (i < line.length() && n < 4) {
        while (i < line.length() && (line[i] == ' ' || line[i] == '\t')) i++;
        if (i >= line.length()) break;
        size_t start = i;
        while (i < line.length() && line[i] != ' ' && line[i] != '\t') i++;
        words[n++] = line.substr(start, i - start);
    }
    return n;
}

int PuzzleStore::loadFile(const std::string& path, int& skipped, bool& opened) {
    skipped = 0;
    std::ifstream in(path.c_str());
    opened = in.is_open();
    if (!opened) return 0;

    int added = 0;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line[line.length() - 1] == '\r') line.erase(line.length() - 1);
        std::string words[4];
        int n = splitWords(line, words);
        if (n == 0 || words[0][0] == '#') continue;  // blank line or comment

        std::string id, grid, solution;
        int status = STATUS_NOT_CHECKED;
        if (n == 1 || words[0].length() == 81) {  // the line has only a grid
            grid = words[0];
            id = makeAutoId();
        } else {
            id = words[0];
            grid = words[1];
            if (n >= 3) {
                status = std::atoi(words[2].c_str());
                if (status < 0 || status > 3) status = STATUS_NOT_CHECKED;
            }
            if (n >= 4 && words[3] != "-") solution = words[3];
        }
        if (add(id, grid, status, solution) == ADD_OK) added++;
        else skipped++;
    }
    return added;
}

// Format of each line: ID GRID STATUS SOLUTION  ("-" when there is no solution yet)
bool PuzzleStore::saveFile(const std::string& path) const {
    std::ofstream out(path.c_str());
    if (!out.is_open()) return false;
    out << "# P14 Sudoku puzzle database: ID GRID STATUS SOLUTION\n";
    out << "# STATUS 0=not checked 1=unique 2=multiple 3=no solution\n";
    for (int i = 0; i < count; i++) {
        out << records[i].id << ' ' << records[i].grid << ' ' << records[i].status << ' '
            << (records[i].solution.empty() ? "-" : records[i].solution) << '\n';
    }
    return true;
}
