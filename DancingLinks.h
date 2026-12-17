// DancingLinks.h
// Data structure 4: circular doubly linked lists (Knuth's Dancing Links).
// Every node is linked left/right (its row) and up/down (its column), and
// every list is circular. A column header knows how many nodes it has.
// Algorithm X searches for a set of rows that covers every primary column
// exactly once (an "exact cover"). Secondary columns may be covered at most
// once (used for N-Queens diagonals).
#ifndef DANCINGLINKS_H
#define DANCINGLINKS_H

struct DLXNode {
    DLXNode* L;          // left neighbour  (same row)
    DLXNode* R;          // right neighbour (same row)
    DLXNode* U;          // node above      (same column)
    DLXNode* D;          // node below      (same column)
    DLXNode* C;          // column header of this node
    int rowId;           // which matrix row this node belongs to (-1 for headers)
    int size;            // for column headers: number of nodes in the column
    DLXNode* nextAlloc;  // list of every allocated node, used only by the destructor
};

class DancingLinks {
private:
    DLXNode* root;       // header of the list of primary columns
    DLXNode** columns;   // column headers, index 0 .. numPrimary+numSecondary-1
    int numPrimary;
    int numSecondary;
    DLXNode* allocList;  // every node we created (so we can delete them all)

    int* partial;        // rows chosen on the current search path
    int* best;           // rows of the first solution found
    int bestSize;
    int solutionsFound;
    int maxSolutions;    // stop after this many solutions
    long long steps;     // number of rows tried (search nodes)
    bool limitHit;

    DLXNode* newNode();
    void cover(DLXNode* c);
    void uncover(DLXNode* c);
    void search(int k);

public:
    static const long long STEP_LIMIT = 200000000LL;

    DancingLinks(int primaryColumns, int secondaryColumns);
    ~DancingLinks();

    DancingLinks(const DancingLinks&) = delete;
    DancingLinks& operator=(const DancingLinks&) = delete;

    // Adds one matrix row that has a 1 in each of the given columns.
    void addRow(int rowId, const int* cols, int n);

    // Runs Algorithm X. Stops after maxSol solutions. Returns solutions found.
    int solve(int maxSol);

    long long getSteps() const { return steps; }
    int getSolutionSize() const { return bestSize; }
    int getSolutionRow(int i) const;
    bool hitLimit() const { return limitHit; }
};

#endif
