// main.cpp
// CS 216L Data Structures Lab Project - G14 / P14
// Exact Cover Puzzle Solver (Sudoku and N-Queens)
// Rameesha Ulfat (2502140)
//
// Menu-driven console program. Data structures used (all written from scratch):
//   Grid2D<T>     - 2D array (Sudoku board, N-Queens board, "used digit" tables)
//   Stack<T>      - linked stack (non-recursive backtracking)
//   DancingLinks  - circular doubly linked lists (Algorithm X)
//   HashTable<V>  - chained hash table (puzzle lookup by ID, duplicate detection)
#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include "../include/PuzzleStore.h"
#include "../include/SudokuSolver.h"
#include "../include/NQueensSolver.h"
#include "../include/InputHelper.h"

using namespace std;

const string DB_FILE = "data/puzzle_db.txt";            // saved database (all puzzles + results)
const string DATASET_FILE = "data/sudoku_puzzles.txt";  // generated dataset (first run only)
const string REPORT_FILE = "data/comparison_report.txt";
const string QUEENS_FILE = "data/nqueens_history.txt";

// ---------- small helpers ----------

static int countClues(const string& grid) {
    int clues = 0;
    for (size_t i = 0; i < grid.length(); i++)
        if (grid[i] != '0') clues++;
    return clues;
}

static string fixed2(double v) {  // number with 2 decimals, without <iomanip>
    long long scaled = (long long)(v * 100.0 + 0.5);
    string frac = to_string(scaled % 100);
    if (frac.length() < 2) frac = "0" + frac;
    return to_string(scaled / 100) + "." + frac;
}

static string padRight(const string& s, int width) {
    string out = s;
    while ((int)out.length() < width) out += ' ';
    return out;
}

static string padLeft(const string& s, int width) {
    string out = s;
    while ((int)out.length() < width) out = " " + out;
    return out;
}

static bool waitForEnter() {
    string dummy;
    return InputHelper::readLine("\nPress Enter to return to the menu...", dummy);
}

// Asks for a puzzle ID and finds it with the hash table. nullptr if not found.
static PuzzleRecord* askForPuzzle(PuzzleStore& store, bool& inputOk) {
    string id;
    inputOk = InputHelper::readLine("Enter puzzle ID (e.g. S0001): ", id);
    if (!inputOk) return nullptr;
    if (id.empty()) {
        cout << "  ! Empty ID.\n";
        return nullptr;
    }
    PuzzleRecord* rec = store.findById(id);
    if (rec == nullptr) cout << "  ! No puzzle with ID \"" << id << "\" exists.\n";
    return rec;
}

static int statusFromCount(const SolveResult& r) {
    if (r.hitLimit) return STATUS_NOT_CHECKED;
    if (r.solutions == 0) return STATUS_NONE;
    if (r.solutions == 1) return STATUS_UNIQUE;
    return STATUS_MULTIPLE;
}

// ---------- menu actions ----------

static void showMenu(const PuzzleStore& store) {
    cout << "\n==================================================================\n";
    cout << "  P14  EXACT COVER PUZZLE SOLVER  (Sudoku and N-Queens)\n";
    cout << "  Puzzles in database: " << store.size() << "\n";
    cout << "==================================================================\n";
    cout << "   1. List puzzles               8. N-Queens: Backtracking (stack)\n";
    cout << "   2. View puzzle by ID          9. N-Queens: Algorithm X (DLX)\n";
    cout << "   3. Add a new Sudoku puzzle   10. Compare on Sudoku puzzles\n";
    cout << "   4. Delete a puzzle           11. Compare on N-Queens (N=1..12)\n";
    cout << "   5. Sudoku: Backtracking      12. Import puzzles from a file\n";
    cout << "   6. Sudoku: Algorithm X (DLX) 13. Save database\n";
    cout << "   7. Check number of solutions  0. Save and exit\n";
    cout << "------------------------------------------------------------------\n";
}

static void listPuzzles(PuzzleStore& store) {
    int total = store.size();
    if (total == 0) {
        cout << "  The database is empty. Use option 3 or 12 to add puzzles.\n";
        return;
    }
    int counts[4] = {0, 0, 0, 0};
    for (int i = 0; i < total; i++) counts[store.at(i)->status]++;
    cout << "  Total: " << total << "  | unique: " << counts[STATUS_UNIQUE]
         << "  | multiple: " << counts[STATUS_MULTIPLE] << "  | no solution: " << counts[STATUS_NONE]
         << "  | not checked: " << counts[STATUS_NOT_CHECKED] << "\n";

    int start;
    if (!InputHelper::readInt("Show 15 puzzles starting from number (1-" + to_string(total) + "): ", 1, total, start)) return;
    cout << "\n   No.  ID          Clues  Status\n";
    cout << "  ----  ----------  -----  ----------------------\n";
    for (int i = start - 1; i < total && i < start - 1 + 15; i++) {
        PuzzleRecord* r = store.at(i);
        cout << "  " << padLeft(to_string(i + 1), 4) << "  " << padRight(r->id, 10) << "  "
             << padLeft(to_string(countClues(r->grid)), 5) << "  " << PuzzleStore::statusName(r->status) << "\n";
    }
}

static void viewPuzzle(PuzzleStore& store) {
    bool ok;
    PuzzleRecord* rec = askForPuzzle(store, ok);
    if (rec == nullptr) return;
    cout << "\n  Puzzle " << rec->id << "  (" << countClues(rec->grid) << " clues, "
         << PuzzleStore::statusName(rec->status) << ")\n";
    SudokuSolver::printGrid(rec->grid);
    if (!rec->solution.empty()) {
        cout << "  Saved solution:\n";
        SudokuSolver::printGrid(rec->solution);
    }
}

static void addPuzzle(PuzzleStore& store) {
    string id, grid, error;
    if (!InputHelper::readLine("Enter new puzzle ID (letters/digits, blank = automatic): ", id)) return;
    if (id.empty()) id = store.makeAutoId();
    if (!PuzzleStore::validId(id)) {
        cout << "  ! Invalid ID. Use 1-20 letters, digits, '_' or '-'.\n";
        return;
    }
    if (store.findById(id) != nullptr) {
        cout << "  ! Duplicate ID: \"" << id << "\" already exists.\n";
        return;
    }
    cout << "Type the 81 cells row by row (use 0 or . for empty cells):\n";
    if (!InputHelper::readLine("> ", grid)) return;
    if (!PuzzleStore::normalizeGrid(grid, error)) {
        cout << "  ! Invalid puzzle: " << error << ".\n";
        return;
    }
    PuzzleRecord* same = store.findByGrid(grid);
    if (same != nullptr) {
        cout << "  ! This exact puzzle is already stored as ID " << same->id << ".\n";
        return;
    }
    int status = SudokuSolver::givensConsistent(grid) ? STATUS_NOT_CHECKED : STATUS_NONE;
    store.add(id, grid, status, "");
    cout << "  Puzzle added with ID " << id << ".\n";
    SudokuSolver::printGrid(grid);
    if (status == STATUS_NONE)
        cout << "  Note: some given digits clash, so this puzzle has NO solution.\n";
}

static void deletePuzzle(PuzzleStore& store) {
    bool ok;
    PuzzleRecord* rec = askForPuzzle(store, ok);
    if (rec == nullptr) return;
    string id = rec->id, answer;
    if (!InputHelper::readLine("Delete puzzle " + id + "? (y/n): ", answer)) return;
    if (answer == "y" || answer == "Y") {
        store.remove(id);
        cout << "  Puzzle " << id << " deleted.\n";
    } else {
        cout << "  Nothing deleted.\n";
    }
}

static void solveSudoku(PuzzleStore& store, const SudokuSolver& solver, bool useDLX) {
    bool ok;
    PuzzleRecord* rec = askForPuzzle(store, ok);
    if (rec == nullptr) return;
    cout << "\n  Puzzle " << rec->id << " (" << countClues(rec->grid) << " clues):\n";
    SudokuSolver::printGrid(rec->grid);

    SolveResult r = useDLX ? solver.solveDLX(rec->grid, 1) : solver.solveBacktracking(rec->grid, 1);
    cout << "  Method : " << (useDLX ? "Algorithm X with Dancing Links" : "Backtracking with own stack (no recursion)") << "\n";
    if (r.solutions > 0) {
        cout << "  Solved!\n";
        SudokuSolver::printGrid(r.solution);
        rec->solution = r.solution;
    } else if (r.hitLimit) {
        cout << "  Stopped: step limit reached before finding an answer.\n";
    } else {
        cout << "  This puzzle has NO solution.\n";
        rec->status = STATUS_NONE;
        rec->solution = "";
    }
    cout << "  Steps  : " << r.steps << "\n";
    cout << "  Time   : " << fixed2(r.ms) << " ms\n";
}

static void checkUniqueness(PuzzleStore& store, const SudokuSolver& solver) {
    bool ok;
    PuzzleRecord* rec = askForPuzzle(store, ok);
    if (rec == nullptr) return;
    SudokuSolver::printGrid(rec->grid);
    // Search for up to 2 solutions: 0 = none, 1 = unique, 2 = more than one.
    SolveResult dlx = solver.solveDLX(rec->grid, 2);
    SolveResult bt = solver.solveBacktracking(rec->grid, 2);
    rec->status = statusFromCount(dlx);
    if (dlx.solutions > 0) rec->solution = dlx.solution;
    cout << "  Algorithm X : " << dlx.solutions << (dlx.solutions >= 2 ? "+" : "") << " solution(s), "
         << dlx.steps << " steps\n";
    cout << "  Backtracking: " << bt.solutions << (bt.solutions >= 2 ? "+" : "") << " solution(s), "
         << bt.steps << " steps" << (bt.hitLimit ? " (step limit)" : "") << "\n";
    cout << "  Result      : " << PuzzleStore::statusName(rec->status) << "\n";
}

static void solveQueens(NQueensSolver& queens, bool useDLX) {
    int n, mode;
    if (!InputHelper::readInt("Board size N (1-" + to_string(NQueensSolver::MAX_N) + "): ", 1, NQueensSolver::MAX_N, n)) return;
    if (!InputHelper::readInt("1 = find one solution, 2 = count all solutions (N <= 13): ", 1, 2, mode)) return;
    if (mode == 2 && n > NQueensSolver::MAX_N_COUNT_ALL) {
        cout << "  ! Counting all solutions is limited to N <= " << NQueensSolver::MAX_N_COUNT_ALL << " to keep it fast.\n";
        return;
    }
    bool countAll = (mode == 2);
    QueensResult r = useDLX ? queens.solveDLX(n, countAll) : queens.solveBacktracking(n, countAll);
    cout << "\n  " << n << "-Queens using " << (useDLX ? "Algorithm X (Dancing Links)" : "Backtracking (own stack)") << "\n";
    if (r.solutions == 0) {
        cout << "  No solution exists for N = " << n << ".\n";
    } else {
        cout << "  First solution:\n";
        queens.printBoard();
    }
    if (countAll) cout << "  Total solutions: " << r.solutions << "\n";
    cout << "  Steps: " << r.steps << "   Time: " << fixed2(r.ms) << " ms\n";

    ofstream out(QUEENS_FILE.c_str(), ios::app);  // keep a history of every run
    if (out.is_open())
        out << (useDLX ? "DLX" : "Backtracking") << " N=" << n << (countAll ? " count-all" : " first")
            << " solutions=" << r.solutions << " steps=" << r.steps << " ms=" << fixed2(r.ms) << "\n";
}

static void compareSudoku(PuzzleStore& store, const SudokuSolver& solver) {
    int total = store.size();
    if (total == 0) {
        cout << "  The database is empty.\n";
        return;
    }
    int minK = (total < 50) ? total : 50;
    int k;
    if (!InputHelper::readInt("How many puzzles to compare (" + to_string(minK) + "-" + to_string(total) + "): ", minK, total, k)) return;
    cout << "  Running both solvers on " << k << " puzzles (each looks for up to 2 solutions)...\n";

    long long* btSteps = new long long[k];
    long long* dlxSteps = new long long[k];
    int* btSol = new int[k];
    int* dlxSol = new int[k];
    double btTotalMs = 0, dlxTotalMs = 0;
    long long btTotalSteps = 0, dlxTotalSteps = 0;
    int agree = 0, unique = 0, multiple = 0, none = 0, limits = 0, dlxWins = 0;

    // Time each method over the whole batch (clock() is too coarse for one puzzle).
    clock_t t0 = clock();
    for (int i = 0; i < k; i++) {
        SolveResult r = solver.solveBacktracking(store.at(i)->grid, 2);
        btSteps[i] = r.steps;
        btSol[i] = r.hitLimit ? -1 : r.solutions;
        if (r.hitLimit) limits++;
    }
    btTotalMs = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;

    t0 = clock();
    for (int i = 0; i < k; i++) {
        PuzzleRecord* rec = store.at(i);
        SolveResult r = solver.solveDLX(rec->grid, 2);
        dlxSteps[i] = r.steps;
        dlxSol[i] = r.hitLimit ? -1 : r.solutions;
        rec->status = statusFromCount(r);
        if (r.solutions > 0) rec->solution = r.solution;
    }
    dlxTotalMs = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;

    ofstream rep(REPORT_FILE.c_str());
    rep << "Backtracking vs Algorithm X (DLX) on " << k << " Sudoku puzzles (search for up to 2 solutions)\n";
    rep << "No.  ID          Clues  BT_steps     DLX_steps  Solutions  Result\n";
    cout << "\n   No.  ID          Clues    BT steps   DLX steps  Result\n";
    cout << "  ----  ----------  -----  ----------  ----------  ------------------\n";
    for (int i = 0; i < k; i++) {
        PuzzleRecord* rec = store.at(i);
        btTotalSteps += btSteps[i];
        dlxTotalSteps += dlxSteps[i];
        if (btSol[i] == dlxSol[i]) agree++;
        if (dlxSteps[i] < btSteps[i]) dlxWins++;
        if (dlxSol[i] == 0) none++;
        else if (dlxSol[i] == 1) unique++;
        else if (dlxSol[i] == 2) multiple++;
        string line = padLeft(to_string(i + 1), 4) + "  " + padRight(rec->id, 10) + "  " +
                      padLeft(to_string(countClues(rec->grid)), 5) + "  " + padLeft(to_string(btSteps[i]), 10) + "  " +
                      padLeft(to_string(dlxSteps[i]), 10) + "  ";
        rep << line << padLeft(to_string(dlxSol[i]), 9) << "  " << PuzzleStore::statusName(rec->status) << "\n";
        if (i < 12) cout << "  " << line << PuzzleStore::statusName(rec->status) << "\n";
    }
    if (k > 12) cout << "  ... (" << (k - 12) << " more rows in " << REPORT_FILE << ")\n";

    cout << "\n  SUMMARY (" << k << " puzzles)               Backtracking    Algorithm X\n";
    cout << "  Total steps                     " << padLeft(to_string(btTotalSteps), 14) << "  " << padLeft(to_string(dlxTotalSteps), 13) << "\n";
    cout << "  Average steps per puzzle        " << padLeft(fixed2((double)btTotalSteps / k), 14) << "  " << padLeft(fixed2((double)dlxTotalSteps / k), 13) << "\n";
    cout << "  Total time (ms)                 " << padLeft(fixed2(btTotalMs), 14) << "  " << padLeft(fixed2(dlxTotalMs), 13) << "\n";
    cout << "  DLX used fewer steps on " << dlxWins << " of " << k << " puzzles. Both agree on " << agree << " of " << k << ".\n";
    cout << "  Unique: " << unique << "   Multiple solutions: " << multiple << "   No solution: " << none
         << "   Step limit: " << limits << "\n";
    cout << "  Full table saved to " << REPORT_FILE << "\n";

    rep << "\nTotal steps: backtracking=" << btTotalSteps << " dlx=" << dlxTotalSteps << "\n";
    rep << "Total time ms: backtracking=" << fixed2(btTotalMs) << " dlx=" << fixed2(dlxTotalMs) << "\n";
    rep << "Unique=" << unique << " Multiple=" << multiple << " None=" << none << " Agree=" << agree << "/" << k << "\n";

    delete[] btSteps;
    delete[] dlxSteps;
    delete[] btSol;
    delete[] dlxSol;
}

static void compareQueens(NQueensSolver& queens) {
    cout << "\n   N   Solutions    BT steps   BT ms    DLX steps  DLX ms\n";
    cout << "  --  ---------  ----------  ------  -----------  ------\n";
    ofstream rep("data/nqueens_comparison.txt");
    rep << "N Solutions BT_steps BT_ms DLX_steps DLX_ms\n";
    for (int n = 1; n <= 12; n++) {
        QueensResult bt = queens.solveBacktracking(n, true);
        QueensResult dx = queens.solveDLX(n, true);
        cout << "  " << padLeft(to_string(n), 2) << "  " << padLeft(to_string(bt.solutions), 9) << "  "
             << padLeft(to_string(bt.steps), 10) << "  " << padLeft(fixed2(bt.ms), 6) << "  "
             << padLeft(to_string(dx.steps), 11) << "  " << padLeft(fixed2(dx.ms), 6)
             << (bt.solutions == dx.solutions ? "" : "  MISMATCH") << "\n";
        rep << n << ' ' << bt.solutions << ' ' << bt.steps << ' ' << fixed2(bt.ms) << ' ' << dx.steps << ' ' << fixed2(dx.ms) << "\n";
    }
    cout << "  Both methods count every solution. Saved to data/nqueens_comparison.txt\n";
}

static void importPuzzles(PuzzleStore& store) {
    string path;
    if (!InputHelper::readLine("File path (e.g. data/sample_import.txt): ", path)) return;
    if (path.empty()) {
        cout << "  ! Empty path.\n";
        return;
    }
    int skipped;
    bool opened;
    int added = store.loadFile(path, skipped, opened);
    if (!opened) {
        cout << "  ! Could not open \"" << path << "\".\n";
        return;
    }
    cout << "  Imported " << added << " puzzle(s). Skipped " << skipped
         << " line(s) (bad format, duplicate ID or duplicate puzzle).\n";
}

static void saveDatabase(const PuzzleStore& store) {
    if (store.saveFile(DB_FILE)) cout << "  Saved " << store.size() << " puzzles to " << DB_FILE << "\n";
    else cout << "  ! Could not write " << DB_FILE << " (run the program from the project folder).\n";
}

int main() {
    PuzzleStore store;
    SudokuSolver sudoku;
    NQueensSolver queens;

    int skipped;
    bool opened;
    int loaded = store.loadFile(DB_FILE, skipped, opened);
    if (opened) {
        cout << "Loaded " << loaded << " puzzles from " << DB_FILE << ".\n";
    } else {
        loaded = store.loadFile(DATASET_FILE, skipped, opened);
        if (opened) cout << "First run: loaded " << loaded << " puzzles from " << DATASET_FILE << ".\n";
        else cout << "No data file found. Run data/generator first, or add puzzles by hand.\n";
    }
    if (skipped > 0) cout << "Skipped " << skipped << " bad or duplicate line(s).\n";

    while (true) {
        showMenu(store);
        int choice;
        if (!InputHelper::readInt("Enter your choice (0-13): ", 0, 13, choice)) break;  // input ended
        if (choice == 0) break;
        cout << "\n";
        switch (choice) {
            case 1: listPuzzles(store); break;
            case 2: viewPuzzle(store); break;
            case 3: addPuzzle(store); break;
            case 4: deletePuzzle(store); break;
            case 5: solveSudoku(store, sudoku, false); break;
            case 6: solveSudoku(store, sudoku, true); break;
            case 7: checkUniqueness(store, sudoku); break;
            case 8: solveQueens(queens, false); break;
            case 9: solveQueens(queens, true); break;
            case 10: compareSudoku(store, sudoku); break;
            case 11: compareQueens(queens); break;
            case 12: importPuzzles(store); break;
            case 13: saveDatabase(store); break;
        }
        if (!waitForEnter()) break;
    }
    saveDatabase(store);
    cout << "Goodbye!\n";
    return 0;
}
