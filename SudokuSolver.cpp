// SudokuSolver.cpp
#include "../include/SudokuSolver.h"
#include "../include/Grid2D.h"
#include "../include/Stack.h"
#include "../include/DancingLinks.h"
#include <iostream>
#include <ctime>

// One decision of the backtracking search: the empty cell number 'pos'
// (index into the list of empty cells) was given the digit 'digit'.
struct Move {
    int pos;
    int digit;
    Move() : pos(0), digit(0) {}
    Move(int p, int d) : pos(p), digit(d) {}
};

static int boxOf(int r, int c) { return (r / 3) * 3 + c / 3; }

static double elapsedMs(clock_t start) {
    return (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
}

bool SudokuSolver::givensConsistent(const std::string& puzzle) {
    if (puzzle.length() != 81) return false;
    Grid2D<bool> rowUsed(9, 10, false), colUsed(9, 10, false), boxUsed(9, 10, false);
    for (int i = 0; i < 81; i++) {
        int d = puzzle[i] - '0';
        if (d < 0 || d > 9) return false;
        if (d == 0) continue;
        int r = i / 9, c = i % 9, b = boxOf(r, c);
        if (rowUsed.get(r, d) || colUsed.get(c, d) || boxUsed.get(b, d)) return false;
        rowUsed.set(r, d, true);
        colUsed.set(c, d, true);
        boxUsed.set(b, d, true);
    }
    return true;
}

// ---------------- Method 1: backtracking with our own stack ----------------
// Walk the empty cells in order. In each cell try the next digit that does not
// clash. If none fits, pop the last move from the stack and try its next digit.
SolveResult SudokuSolver::solveBacktracking(const std::string& puzzle, int maxSolutions) const {
    SolveResult res;
    clock_t start = clock();
    if (maxSolutions < 1) maxSolutions = 1;
    if (!givensConsistent(puzzle)) {  // clashing givens: no solution at all
        res.ms = elapsedMs(start);
        return res;
    }

    Grid2D<int> board(9, 9, 0);
    // xxxUsed(i, d) is true when digit d is already in row/column/box i.
    Grid2D<bool> rowUsed(9, 10, false), colUsed(9, 10, false), boxUsed(9, 10, false);
    int empties[81];
    int emptyCount = 0;

    for (int i = 0; i < 81; i++) {
        int r = i / 9, c = i % 9, d = puzzle[i] - '0';
        if (d == 0) { empties[emptyCount++] = i; continue; }
        board.set(r, c, d);
        rowUsed.set(r, d, true);
        colUsed.set(c, d, true);
        boxUsed.set(boxOf(r, c), d, true);
    }

    Stack<Move> moves;
    int pos = 0;      // which empty cell we are filling now
    int tryFrom = 1;  // first digit to try in that cell

    while (true) {
        if (pos == emptyCount) {  // every empty cell is filled: a solution
            res.solutions++;
            if (res.solutions == 1) {
                res.solution = "";
                for (int i = 0; i < 81; i++) res.solution += (char)('0' + board.get(i / 9, i % 9));
            }
            if (res.solutions >= maxSolutions) break;
            // Look for another solution: undo the last move and continue.
            Move m;
            if (!moves.pop(m)) break;  // puzzle had no empty cells at all
            int cell = empties[m.pos], r = cell / 9, c = cell % 9;
            board.set(r, c, 0);
            rowUsed.set(r, m.digit, false);
            colUsed.set(c, m.digit, false);
            boxUsed.set(boxOf(r, c), m.digit, false);
            pos = m.pos;
            tryFrom = m.digit + 1;
            continue;
        }
        if (res.steps >= STEP_LIMIT) { res.hitLimit = true; break; }

        int cell = empties[pos], r = cell / 9, c = cell % 9, b = boxOf(r, c);
        bool placed = false;
        for (int d = tryFrom; d <= 9; d++) {
            if (!rowUsed.get(r, d) && !colUsed.get(c, d) && !boxUsed.get(b, d)) {
                board.set(r, c, d);
                rowUsed.set(r, d, true);
                colUsed.set(c, d, true);
                boxUsed.set(b, d, true);
                moves.push(Move(pos, d));
                res.steps++;
                pos++;
                tryFrom = 1;
                placed = true;
                break;
            }
        }
        if (!placed) {  // dead end: backtrack
            Move m;
            if (!moves.pop(m)) break;  // stack empty: the whole search is finished
            int pc = empties[m.pos], pr = pc / 9, pcol = pc % 9;
            board.set(pr, pcol, 0);
            rowUsed.set(pr, m.digit, false);
            colUsed.set(pcol, m.digit, false);
            boxUsed.set(boxOf(pr, pcol), m.digit, false);
            pos = m.pos;
            tryFrom = m.digit + 1;
        }
    }
    res.ms = elapsedMs(start);
    return res;
}

// ---------------- Method 2: Algorithm X with Dancing Links ----------------
// Exact cover matrix: 324 columns =
//   81 "cell (r,c) is filled" + 81 "row r has digit d"
// + 81 "column c has digit d" + 81 "box b has digit d".
// One matrix row per (cell, digit) choice: rowId = cell*9 + (d-1).
SolveResult SudokuSolver::solveDLX(const std::string& puzzle, int maxSolutions) const {
    SolveResult res;
    clock_t start = clock();
    if (maxSolutions < 1) maxSolutions = 1;
    if (!givensConsistent(puzzle)) {
        res.ms = elapsedMs(start);
        return res;
    }

    DancingLinks dlx(324, 0);
    int cols[4];
    for (int cell = 0; cell < 81; cell++) {
        int r = cell / 9, c = cell % 9, b = boxOf(r, c);
        int given = puzzle[cell] - '0';
        for (int d = 1; d <= 9; d++) {
            if (given != 0 && d != given) continue;  // a given cell has one choice only
            cols[0] = cell;
            cols[1] = 81 + r * 9 + (d - 1);
            cols[2] = 162 + c * 9 + (d - 1);
            cols[3] = 243 + b * 9 + (d - 1);
            dlx.addRow(cell * 9 + (d - 1), cols, 4);
        }
    }

    res.solutions = dlx.solve(maxSolutions);
    res.steps = dlx.getSteps();
    res.hitLimit = dlx.hitLimit();
    if (res.solutions > 0) {
        res.solution = std::string(81, '0');
        for (int i = 0; i < dlx.getSolutionSize(); i++) {
            int rowId = dlx.getSolutionRow(i);
            res.solution[rowId / 9] = (char)('1' + rowId % 9);
        }
    }
    res.ms = elapsedMs(start);
    return res;
}

void SudokuSolver::printGrid(const std::string& puzzle) {
    if (puzzle.length() != 81) {
        std::cout << "  (invalid grid)\n";
        return;
    }
    for (int r = 0; r < 9; r++) {
        if (r % 3 == 0) std::cout << "  +-------+-------+-------+\n";
        std::cout << "  ";
        for (int c = 0; c < 9; c++) {
            if (c % 3 == 0) std::cout << "| ";
            char ch = puzzle[r * 9 + c];
            std::cout << (ch == '0' ? '.' : ch) << ' ';
        }
        std::cout << "|\n";
    }
    std::cout << "  +-------+-------+-------+\n";
}
