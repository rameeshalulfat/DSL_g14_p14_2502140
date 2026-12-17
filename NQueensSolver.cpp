// NQueensSolver.cpp
#include "../include/NQueensSolver.h"
#include "../include/Stack.h"
#include "../include/Grid2D.h"
#include "../include/DancingLinks.h"
#include <iostream>
#include <ctime>

// One decision: a queen was put in (row, col).
struct QueenMove {
    int row;
    int col;
    QueenMove() : row(0), col(0) {}
    QueenMove(int r, int c) : row(r), col(c) {}
};

static double elapsedMs(clock_t start) {
    return (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
}

NQueensSolver::NQueensSolver() : n(0), firstSolution(nullptr) {}

NQueensSolver::~NQueensSolver() {
    delete[] firstSolution;
}

void NQueensSolver::resetSolution(int size) {
    delete[] firstSolution;
    n = size;
    firstSolution = new int[size];
    for (int i = 0; i < size; i++) firstSolution[i] = -1;
}

bool NQueensSolver::hasSolution() const {
    return firstSolution != nullptr && n > 0 && firstSolution[0] != -1;
}

// ---------------- Method 1: backtracking with our own stack ----------------
// Put one queen per row. In each row try the next safe column. If no column
// is safe, pop the previous queen from the stack and move it one column right.
QueensResult NQueensSolver::solveBacktracking(int size, bool countAll) {
    QueensResult res;
    clock_t start = clock();
    resetSolution(size);

    // usedCol[c], usedDiag1[r+c], usedDiag2[r-c+size-1]
    Grid2D<bool> used(3, 2 * size, false);
    const int COL = 0, DIAG1 = 1, DIAG2 = 2;
    Grid2D<int> queenCol(1, size, -1);  // current column of the queen in each row

    Stack<QueenMove> moves;
    int row = 0;
    int startCol = 0;

    while (true) {
        if (row == size) {  // all rows have a queen: a solution
            res.solutions++;
            if (res.solutions == 1)
                for (int r = 0; r < size; r++) firstSolution[r] = queenCol.get(0, r);
            if (!countAll) break;
            QueenMove m;
            if (!moves.pop(m)) break;
            used.set(COL, m.col, false);
            used.set(DIAG1, m.row + m.col, false);
            used.set(DIAG2, m.row - m.col + size - 1, false);
            row = m.row;
            startCol = m.col + 1;
            continue;
        }
        if (res.steps >= STEP_LIMIT) { res.hitLimit = true; break; }

        bool placed = false;
        for (int c = startCol; c < size; c++) {
            if (!used.get(COL, c) && !used.get(DIAG1, row + c) && !used.get(DIAG2, row - c + size - 1)) {
                used.set(COL, c, true);
                used.set(DIAG1, row + c, true);
                used.set(DIAG2, row - c + size - 1, true);
                queenCol.set(0, row, c);
                moves.push(QueenMove(row, c));
                res.steps++;
                row++;
                startCol = 0;
                placed = true;
                break;
            }
        }
        if (!placed) {  // backtrack
            QueenMove m;
            if (!moves.pop(m)) break;  // stack empty: search finished
            used.set(COL, m.col, false);
            used.set(DIAG1, m.row + m.col, false);
            used.set(DIAG2, m.row - m.col + size - 1, false);
            row = m.row;
            startCol = m.col + 1;
        }
    }
    res.ms = elapsedMs(start);
    return res;
}

// ---------------- Method 2: Algorithm X with Dancing Links ----------------
// Primary columns: row r -> r, column c -> size + c.
// Secondary columns: diagonal r+c -> 2*size + (r+c),
//                    anti-diagonal r-c -> 2*size + (2*size-1) + (r-c+size-1).
// Matrix row id for a queen at (r,c) = r*size + c.
QueensResult NQueensSolver::solveDLX(int size, bool countAll) {
    QueensResult res;
    clock_t start = clock();
    resetSolution(size);

    int diagCount = 2 * size - 1;
    DancingLinks dlx(2 * size, 2 * diagCount);
    int cols[4];
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            cols[0] = r;
            cols[1] = size + c;
            cols[2] = 2 * size + (r + c);
            cols[3] = 2 * size + diagCount + (r - c + size - 1);
            dlx.addRow(r * size + c, cols, 4);
        }
    }

    int limit = countAll ? 2000000000 : 1;
    res.solutions = dlx.solve(limit);
    res.steps = dlx.getSteps();
    res.hitLimit = dlx.hitLimit();
    for (int i = 0; i < dlx.getSolutionSize(); i++) {
        int rowId = dlx.getSolutionRow(i);
        firstSolution[rowId / size] = rowId % size;
    }
    res.ms = elapsedMs(start);
    return res;
}

void NQueensSolver::printBoard() const {
    if (!hasSolution()) {
        std::cout << "  (no board to show)\n";
        return;
    }
    Grid2D<char> board(n, n, '.');
    for (int r = 0; r < n; r++) board.set(r, firstSolution[r], 'Q');
    for (int r = 0; r < n; r++) {
        std::cout << "  ";
        for (int c = 0; c < n; c++) std::cout << board.get(r, c) << ' ';
        std::cout << '\n';
    }
}
