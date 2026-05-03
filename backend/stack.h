#pragma once
#include <vector>
#include <stdexcept>

// Custom Stack<T>  LIFO (Last In First Out) 
// Menggunakan singly-linked list sehingga push/pop adalah O(1).
template <typename T>
class Stack {
private:
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& val) : data(val), next(nullptr) {}
    };

    Node* top_node;
    int   count;

public:
    Stack() : top_node(nullptr), count(0) {}

    ~Stack() {
        while (top_node) {
            Node* tmp = top_node;
            top_node = top_node->next;
            delete tmp;
        }
    }

    // Nonaktifkan fungsi copy
    Stack(const Stack&)            = delete;
    Stack& operator=(const Stack&) = delete;

    // push: tambah ke atas 
    void push(const T& val) {
        Node* n = new Node(val);
        n->next  = top_node;
        top_node = n;
        ++count;
    }

    // pop: hapus dari atas 
    T pop() {
        if (isEmpty()) throw std::underflow_error("Stack is empty");
        Node* tmp = top_node;
        T val = tmp->data;
        top_node = top_node->next;
        delete tmp;
        --count;
        return val;
    }

    // peek: lihat bagian atas tanpa menghapus 
    const T& peek() const {
        if (isEmpty()) throw std::underflow_error("Stack is empty");
        return top_node->data;
    }

    bool isEmpty() const { return count == 0; }
    int  size()    const { return count; }
};
