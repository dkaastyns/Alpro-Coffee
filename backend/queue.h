#pragma once
#include <vector>
#include <stdexcept>

// Custom Queue<T>  FIFO (First In First Out) 
// Menggunakan singly-linked list internal sehingga enqueue/dequeue adalah O(1).
template <typename T>
class Queue {
private:
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& val) : data(val), next(nullptr) {}
    };

    Node* head;   // depan (sisi dequeue)
    Node* tail;   // belakang (sisi enqueue)
    int   count;

public:
    Queue() : head(nullptr), tail(nullptr), count(0) {}

    ~Queue() {
        while (head) {
            Node* tmp = head;
            head = head->next;
            delete tmp;
        }
    }

    // Nonaktifkan fungsi copy untuk mencegah double-free
    Queue(const Queue&)            = delete;
    Queue& operator=(const Queue&) = delete;

    // enqueue: tambah ke belakang 
    void enqueue(const T& val) {
        Node* n = new Node(val);
        if (tail) tail->next = n;
        else      head = n;
        tail = n;
        ++count;
    }

    // dequeue: hapus dari depan 
    T dequeue() {
        if (isEmpty()) throw std::underflow_error("Queue is empty");
        Node* tmp = head;
        T val = tmp->data;
        head = head->next;
        if (!head) tail = nullptr;
        delete tmp;
        --count;
        return val;
    }

    // peek: lihat bagian depan tanpa menghapus 
    const T& peek() const {
        if (isEmpty()) throw std::underflow_error("Queue is empty");
        return head->data;
    }

    bool isEmpty() const { return count == 0; }
    int  size()    const { return count; }

    // toVector: snapshot untuk serialisasi JSON 
    std::vector<T> toVector() const {
        std::vector<T> result;
        result.reserve(count);
        Node* cur = head;
        while (cur) {
            result.push_back(cur->data);
            cur = cur->next;
        }
        return result;
    }
};
