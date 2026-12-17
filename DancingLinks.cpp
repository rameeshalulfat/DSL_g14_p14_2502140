// DancingLinks.cpp
// Knuth's Algorithm X using Dancing Links (circular doubly linked lists).
#include "../include/DancingLinks.h"

// Creates a node and remembers it in allocList so the destructor can free it.
DLXNode* DancingLinks::newNode() {
    DLXNode* n = new DLXNode;
    n->L = n->R = n->U = n->D = n;  // a single node is a circular list of itself
    n->C = nullptr;
    n->rowId = -1;
    n->size = 0;
    n->nextAlloc = allocList;
    allocList = n;
    return n;
}

DancingLinks::DancingLinks(int primaryColumns, int secondaryColumns) {
    allocList = nullptr;
    numPrimary = (primaryColumns > 0) ? primaryColumns : 0;
    numSecondary = (secondaryColumns > 0) ? secondaryColumns : 0;
    int total = numPrimary + numSecondary;

    root = newNode();
    columns = new DLXNode*[total > 0 ? total : 1];
    for (int i = 0; i < total; i++) {
        DLXNode* col = newNode();
        col->C = col;
        if (i < numPrimary) {
            // Primary column: insert at the end of the root's circular list.
            col->R = root;
            col->L = root->L;
            root->L->R = col;
            root->L = col;
        }
        // Secondary column: stays linked only to itself, so the search never
        // has to cover it, but rows that use it still remove each other.
        columns[i] = col;
    }

    partial = new int[numPrimary + 1];
    best = new int[numPrimary + 1];
    bestSize = 0;
    solutionsFound = 0;
    maxSolutions = 1;
    steps = 0;
    limitHit = false;
}

DancingLinks::~DancingLinks() {
    // Every node was put in allocList by newNode(), so one walk frees all.
    while (allocList != nullptr) {
        DLXNode* next = allocList->nextAlloc;
        delete allocList;
        allocList = next;
    }
    delete[] columns;
    delete[] partial;
    delete[] best;
}

void DancingLinks::addRow(int rowId, const int* cols, int n) {
    DLXNode* first = nullptr;
    int total = numPrimary + numSecondary;
    for (int i = 0; i < n; i++) {
        if (cols[i] < 0 || cols[i] >= total) continue;  // ignore bad column numbers
        DLXNode* col = columns[cols[i]];
        DLXNode* node = newNode();
        node->rowId = rowId;
        node->C = col;
        // Put the node at the bottom of its column (circular up/down list).
        node->D = col;
        node->U = col->U;
        col->U->D = node;
        col->U = node;
        col->size++;
        // Put the node at the end of this row (circular left/right list).
        if (first == nullptr) {
            first = node;
        } else {
            node->R = first;
            node->L = first->L;
            first->L->R = node;
            first->L = node;
        }
    }
}

// Removes column c from the header list and removes every row that uses c
// from all other columns. Nodes are only unlinked, never deleted, so
// uncover() can put them back in exactly the reverse order.
void DancingLinks::cover(DLXNode* c) {
    c->R->L = c->L;
    c->L->R = c->R;
    for (DLXNode* i = c->D; i != c; i = i->D) {
        for (DLXNode* j = i->R; j != i; j = j->R) {
            j->D->U = j->U;
            j->U->D = j->D;
            j->C->size--;
        }
    }
}

void DancingLinks::uncover(DLXNode* c) {
    for (DLXNode* i = c->U; i != c; i = i->U) {
        for (DLXNode* j = i->L; j != i; j = j->L) {
            j->C->size++;
            j->D->U = j;
            j->U->D = j;
        }
    }
    c->R->L = c;
    c->L->R = c;
}

// Algorithm X. k = number of rows chosen so far.
void DancingLinks::search(int k) {
    if (root->R == root) {  // every primary column is covered: a solution
        solutionsFound++;
        if (solutionsFound == 1) {
            for (int i = 0; i < k; i++) best[i] = partial[i];
            bestSize = k;
        }
        return;
    }

    // Choose the primary column with the fewest rows (fewest choices first).
    DLXNode* c = root->R;
    for (DLXNode* j = root->R; j != root; j = j->R)
        if (j->size < c->size) c = j;
    if (c->size == 0) return;  // dead end: this column can never be covered

    cover(c);
    for (DLXNode* r = c->D; r != c; r = r->D) {
        steps++;
        partial[k] = r->rowId;
        for (DLXNode* j = r->R; j != r; j = j->R) cover(j->C);
        search(k + 1);
        for (DLXNode* j = r->L; j != r; j = j->L) uncover(j->C);
        if (steps >= STEP_LIMIT) limitHit = true;
        if (solutionsFound >= maxSolutions || limitHit) break;
    }
    uncover(c);
}

int DancingLinks::solve(int maxSol) {
    maxSolutions = (maxSol > 0) ? maxSol : 1;
    solutionsFound = 0;
    bestSize = 0;
    steps = 0;
    limitHit = false;
    search(0);
    return solutionsFound;
}

int DancingLinks::getSolutionRow(int i) const {
    if (i < 0 || i >= bestSize) return -1;
    return best[i];
}
