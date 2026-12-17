// generator.cpp
// Dataset generator for P14 (Rameesha Ulfat, 2502140).
// Writes N Sudoku puzzles (default 1000) to data/sudoku_puzzles.txt,
// one per line:  ID GRID   (GRID = 81 digits row by row, 0 = empty)
//
// How a puzzle is made:
//  1. Start from a valid solved grid: cell(r,c) = (r*3 + r/3 + c) % 9 + 1
//  2. Shuffle it without breaking the rules: relabel digits, swap rows
//     inside a band, swap columns inside a stack, swap bands, swap stacks.
//  3. Remove cells. For "normal" puzzles a cell is only removed if the
//     puzzle still has exactly one solution (checked by countSolutions).
// Mix of puzzles (so every feature can be tested):
//   68%  normal  (unique solution, 26-36 clues)
//   20%  sparse  (22-27 random clues, usually MULTIPLE solutions)
//   10%  broken  (a unique puzzle plus one wrong digit that does not
//                 clash directly: NO solution)
//    2%  clash   (two equal digits in one row: NO solution)
//
// Compile: g++ -std=c++17 -o data/generator data/generator.cpp
// Run:     data/generator [count] [seed]
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>

using namespace std;

int grid[9][9];

int randomInt(int lo, int hi) {  // inclusive
    return lo + rand() % (hi - lo + 1);
}

void swapRows(int a, int b) {
    for (int c = 0; c < 9; c++) { int t = grid[a][c]; grid[a][c] = grid[b][c]; grid[b][c] = t; }
}

void swapCols(int a, int b) {
    for (int r = 0; r < 9; r++) { int t = grid[r][a]; grid[r][a] = grid[r][b]; grid[r][b] = t; }
}

void makeSolvedGrid() {
    for (int r = 0; r < 9; r++)
        for (int c = 0; c < 9; c++) grid[r][c] = (r * 3 + r / 3 + c) % 9 + 1;

    // relabel digits with a random permutation
    int perm[10];
    for (int d = 0; d <= 9; d++) perm[d] = d;
    for (int d = 9; d > 1; d--) { int j = randomInt(1, d); int t = perm[d]; perm[d] = perm[j]; perm[j] = t; }
    for (int r = 0; r < 9; r++)
        for (int c = 0; c < 9; c++) grid[r][c] = perm[grid[r][c]];

    for (int k = 0; k < 20; k++) {
        int band = randomInt(0, 2);
        swapRows(band * 3 + randomInt(0, 2), band * 3 + randomInt(0, 2));
        int stack = randomInt(0, 2);
        swapCols(stack * 3 + randomInt(0, 2), stack * 3 + randomInt(0, 2));
    }
    for (int k = 0; k < 3; k++) {
        int a = randomInt(0, 2), b = randomInt(0, 2);
        for (int i = 0; i < 3; i++) swapRows(a * 3 + i, b * 3 + i);
        a = randomInt(0, 2); b = randomInt(0, 2);
        for (int i = 0; i < 3; i++) swapCols(a * 3 + i, b * 3 + i);
    }
}

// Removes random cells until 'clues' filled cells are left.
void removeCells(int clues) {
    int filled = 81;
    while (filled > clues) {
        int r = randomInt(0, 8), c = randomInt(0, 8);
        if (grid[r][c] != 0) { grid[r][c] = 0; filled--; }
    }
}

bool canPlace(int r, int c, int d) {
    for (int i = 0; i < 9; i++)
        if (grid[r][i] == d || grid[i][c] == d) return false;
    int br = (r / 3) * 3, bc = (c / 3) * 3;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (grid[br + i][bc + j] == d) return false;
    return true;
}

// Counts solutions of 'grid' (stops at 'limit'). Picks the empty cell with the
// fewest possible digits first, so it is fast. Used only by the generator.
int countSolutions(int limit) {
    int bestR = -1, bestC = -1, bestCount = 10;
    for (int r = 0; r < 9; r++)
        for (int c = 0; c < 9; c++)
            if (grid[r][c] == 0) {
                int options = 0;
                for (int d = 1; d <= 9; d++) if (canPlace(r, c, d)) options++;
                if (options < bestCount) { bestCount = options; bestR = r; bestC = c; }
            }
    if (bestR == -1) return 1;  // no empty cell: one solution found
    int total = 0;
    for (int d = 1; d <= 9 && total < limit; d++) {
        if (canPlace(bestR, bestC, d)) {
            grid[bestR][bestC] = d;
            total += countSolutions(limit - total);
            grid[bestR][bestC] = 0;
        }
    }
    return total;
}

// Removes cells in random order, keeping the solution unique,
// until 'target' clues are left or no more cells can be removed.
void digUnique(int target) {
    int order[81];
    for (int i = 0; i < 81; i++) order[i] = i;
    for (int i = 80; i > 0; i--) { int j = randomInt(0, i); int t = order[i]; order[i] = order[j]; order[j] = t; }
    int filled = 81;
    for (int i = 0; i < 81 && filled > target; i++) {
        int r = order[i] / 9, c = order[i] % 9;
        int saved = grid[r][c];
        grid[r][c] = 0;
        if (countSolutions(2) == 1) filled--;
        else grid[r][c] = saved;  // removing it made the puzzle ambiguous
    }
}

int main(int argc, char* argv[]) {
    int count = 1000;
    unsigned int seed = 20261016;
    if (argc > 1) count = atoi(argv[1]);
    if (argc > 2) seed = (unsigned int)atoi(argv[2]);
    if (count < 1) count = 1000;
    srand(seed);

    const char* path = "data/sudoku_puzzles.txt";
    ofstream out(path);
    if (!out.is_open()) {
        cout << "Cannot write " << path << " (run from the project folder)\n";
        return 1;
    }
    out << "# P14 Sudoku dataset: ID GRID (0 = empty). Generated with seed " << seed << "\n";

    int normal = 0, sparse = 0, broken = 0, clash = 0;
    for (int n = 1; n <= count; n++) {
        makeSolvedGrid();
        int kind = n % 50;
        if (kind == 0) {  // clash: copy one given digit into another cell of the same row
            removeCells(randomInt(30, 36));
            int r = randomInt(0, 8), from = -1;
            for (int c = 0; c < 9; c++) if (grid[r][c] != 0) from = c;
            if (from == -1) { from = 0; grid[r][0] = 5; }
            int to = (from + 1) % 9;
            grid[r][to] = grid[r][from];
            clash++;
        } else if (kind % 10 == 7 || kind % 10 == 8) {  // 20%: sparse
            removeCells(randomInt(22, 27));
            sparse++;
        } else if (kind % 10 == 9) {  // 10%: broken: add one wrong but non-clashing digit
            int solved[9][9];
            for (int r = 0; r < 9; r++) for (int c = 0; c < 9; c++) solved[r][c] = grid[r][c];
            digUnique(randomInt(30, 36));
            bool done = false;
            for (int tries = 0; tries < 2000 && !done; tries++) {
                int r = randomInt(0, 8), c = randomInt(0, 8), d = randomInt(1, 9);
                // a digit that fits the givens but is not the real answer
                if (grid[r][c] == 0 && d != solved[r][c] && canPlace(r, c, d)) { grid[r][c] = d; done = true; }
            }
            broken++;
        } else {  // normal
            digUnique(randomInt(26, 36));
            normal++;
        }

        string id = to_string(n);
        while (id.length() < 4) id = "0" + id;
        out << "S" << id << ' ';
        for (int r = 0; r < 9; r++)
            for (int c = 0; c < 9; c++) out << grid[r][c];
        out << '\n';
    }
    cout << "Wrote " << count << " puzzles to " << path << "\n";
    cout << "normal=" << normal << " sparse=" << sparse << " broken=" << broken << " clash=" << clash << "\n";
    return 0;
}
