// Stack.h
// Data structure 1: Stack (LIFO) built from scratch as a singly linked list.
// push() and pop() work at the head of the list, so both are O(1).
// Used by the Sudoku and N-Queens backtracking solvers instead of recursion.
#ifndef STACK_H
#define STACK_H

template <typename T>
class Stack {
private:
    struct StackNode {
        T data;
        StackNode* next;
        StackNode(const T& value, StackNode* nextNode) : data(value), next(nextNode) {}
    };

    StackNode* topNode;  // the most recently pushed node
    int count;           // number of items in the stack

public:
    Stack() : topNode(nullptr), count(0) {}

    // Destructor: delete every node that is still in the stack.
    ~Stack() { clear(); }

    // Copying is disabled so two stacks never delete the same nodes.
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    // O(1): new node becomes the top.
    void push(const T& value) {
        topNode = new StackNode(value, topNode);
        count++;
    }

    // O(1): removes the top item. Returns false if the stack is empty.
    bool pop(T& out) {
        if (topNode == nullptr) return false;
        StackNode* oldTop = topNode;
        out = oldTop->data;
        topNode = oldTop->next;
        delete oldTop;
        count--;
        return true;
    }

    // O(1): reads the top item without removing it.
    bool peek(T& out) const {
        if (topNode == nullptr) return false;
        out = topNode->data;
        return true;
    }

    bool isEmpty() const { return topNode == nullptr; }
    int size() const { return count; }

    // O(n): removes all items.
    void clear() {
        while (topNode != nullptr) {
            StackNode* oldTop = topNode;
            topNode = topNode->next;
            delete oldTop;
        }
        count = 0;
    }
};

#endif
