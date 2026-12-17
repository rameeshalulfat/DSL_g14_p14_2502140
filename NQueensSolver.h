// NQueensSolver.h
// Places N queens on an N x N board so that no two attack each other.
//  1) simple backtracking with our own Stack (no recursion)
//  2) Algorithm X with Dancing Links: 2N primary columns (each row, each
//     column exactly once) + 2(2N-1) secondary columns (each diagonal at most once)
#ifndef NQUEENSSOLVER_H
#define NQUEENSSOLVER_H

struct QueensResult {
    long long solutions;
    long long steps;  // queens placed (backtracking) or rows tried (DLX)
    double ms;
    bool hitLimit;
    QueensResult() : solutions(0), steps(0), ms(0.0), hitLimit(false) {}
};

class NQueensSolver {
private:
    int n;               // board size of the last solve
    int* firstSolution;  // firstSolution[row] = column of the queen, or -1

    void resetSolution(int size);

public:
    static const int MAX_N = 20;
    static const int MAX_N_COUNT_ALL = 13;
    static const long long STEP_LIMIT = 200000000LL;

    NQueensSolver();
    ~NQueensSolver();

    NQueensSolver(const NQueensSolver&) = delete;
    NQueensSolver& operator=(const NQueensSolver&) = delete;

    // countAll = false: stop at the first solution. true: count every solution.
    QueensResult solveBacktracking(int size, bool countAll);
    QueensResult solveDLX(int size, bool countAll);

    bool hasSolution() const;
    void printBoard() const;
};

#endif
