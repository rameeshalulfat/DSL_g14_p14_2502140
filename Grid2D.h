// Grid2D.h
// Data structure 2: dynamic 2D array built from scratch (array of row pointers).
// Used for the 9x9 Sudoku board, the "digit already used" tables
// (row / column / box) and the N x N chess board for N-Queens.
#ifndef GRID2D_H
#define GRID2D_H

template <typename T>
class Grid2D {
private:
    int rows;
    int cols;
    T** cells;  // cells[r] is one row of 'cols' items

public:
    // Allocates rows x cols cells and sets every cell to initialValue.
    Grid2D(int numRows, int numCols, const T& initialValue) {
        rows = (numRows > 0) ? numRows : 1;
        cols = (numCols > 0) ? numCols : 1;
        cells = new T*[rows];
        for (int r = 0; r < rows; r++) {
            cells[r] = new T[cols];
            for (int c = 0; c < cols; c++) cells[r][c] = initialValue;
        }
    }

    // Destructor: every new[] above has a matching delete[] here.
    ~Grid2D() {
        for (int r = 0; r < rows; r++) delete[] cells[r];
        delete[] cells;
    }

    Grid2D(const Grid2D&) = delete;
    Grid2D& operator=(const Grid2D&) = delete;

    int getRows() const { return rows; }
    int getCols() const { return cols; }

    bool inside(int r, int c) const { return r >= 0 && r < rows && c >= 0 && c < cols; }

    // O(1) read. Out-of-range reads return the value in cell (0,0) safely.
    T get(int r, int c) const {
        if (!inside(r, c)) return cells[0][0];
        return cells[r][c];
    }

    // O(1) write. Out-of-range writes are ignored.
    void set(int r, int c, const T& value) {
        if (inside(r, c)) cells[r][c] = value;
    }

    // O(rows * cols): sets every cell to the same value.
    void fill(const T& value) {
        for (int r = 0; r < rows; r++)
            for (int c = 0; c < cols; c++) cells[r][c] = value;
    }
};

#endif
