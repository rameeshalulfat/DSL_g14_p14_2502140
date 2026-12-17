// SudokuSolver.h
// Solves 9x9 Sudoku in two ways:
//  1) simple backtracking with our own Stack (no recursion) on a Grid2D board
//  2) Algorithm X with Dancing Links (exact cover, 324 columns, up to 729 rows)
// A puzzle is an 81-character string, row by row, '0' means an empty cell.
#ifndef SUDOKUSOLVER_H
#define SUDOKUSOLVER_H

#include <string>

struct SolveResult {
    int solutions;         // how many solutions were found (stops at maxSolutions)
    long long steps;       // backtracking: digits placed, DLX: rows tried
    double ms;             // time taken in milliseconds
    std::string solution;  // the first solution found (81 chars) or empty
    bool hitLimit;         // true if the search stopped at the step limit
    SolveResult() : solutions(0), steps(0), ms(0.0), solution(""), hitLimit(false) {}
};

class SudokuSolver {
public:
    static const long long STEP_LIMIT = 200000000LL;

    // maxSolutions = 1 to just solve, 2 to also find out if it is unique.
    SolveResult solveBacktracking(const std::string& puzzle, int maxSolutions) const;
    SolveResult solveDLX(const std::string& puzzle, int maxSolutions) const;

    // false if two givens clash (same digit twice in a row, column or box).
    static bool givensConsistent(const std::string& puzzle);

    static void printGrid(const std::string& puzzle);
};

#endif
