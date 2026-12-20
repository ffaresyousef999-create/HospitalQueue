#pragma once

#include <stdexcept>
#include <utility>

template <class T>
struct HeapNode {
    T value;
    int order;
    HeapNode<T>* parent;
    HeapNode<T>* child;
    HeapNode<T>* sibling;

    HeapNode(T v) {
        value = v;
        order = 0;
        parent = nullptr;
        child = nullptr;
        sibling = nullptr;
    }
};

template <class T>
class MergeWatcher {
public:
    virtual ~MergeWatcher() {}
    virtual void step(const HeapNode<T>* winner, const HeapNode<T>* loser) = 0;
};

template <class T>
class BinomialHeap {
public:
    BinomialHeap() {
        head = nullptr;
        count = 0;
    }

    ~BinomialHeap() { deleteTrees(head); }

    BinomialHeap(const BinomialHeap&) = delete;
    BinomialHeap& operator=(const BinomialHeap&) = delete;

    int size() const { return count; }
    bool empty() const { return count == 0; }
    const HeapNode<T>* roots() const { return head; }

    void insert(T item) {
        BinomialHeap one;
        one.head = new HeapNode<T>(item);
        one.count = 1;
        merge(one);
    }

    T extractMin() {
        if (head == nullptr) throw std::out_of_range("extractMin on an empty heap");
        return removeRoot(findMinRoot());
    }

    int merge(BinomialHeap& other, MergeWatcher<T>* watcher = nullptr) {
        if (this == &other) return 0;

        head = joinRootLists(head, other.head);
        count = count + other.count;
        other.head = nullptr;
        other.count = 0;
        if (watcher != nullptr) watcher->step(nullptr, nullptr);
        if (head == nullptr) return 0;

        int links = 0;
        HeapNode<T>* prev = nullptr;
        HeapNode<T>* cur = head;
        HeapNode<T>* next = cur->sibling;

        while (next != nullptr) {
            if (cur->order != next->order) {
                prev = cur;
                cur = next;
            } else if (next->sibling != nullptr && next->sibling->order == cur->order) {
                prev = cur;
                cur = next;
            } else if (next->value < cur->value) {
                if (prev == nullptr) head = next;
                else prev->sibling = next;
                link(cur, next);
                links++;
                if (watcher != nullptr) watcher->step(next, cur);
                cur = next;
            } else {
                cur->sibling = next->sibling;
                link(next, cur);
                links++;
                if (watcher != nullptr) watcher->step(cur, next);
            }
            next = cur->sibling;
        }
        return links;
    }

    HeapNode<T>* find(T target) { return findIn(head, target); }

    void decreased(HeapNode<T>* node) {
        while (node->parent != nullptr && node->value < node->parent->value) {
            std::swap(node->value, node->parent->value);
            node = node->parent;
        }
    }

    T erase(HeapNode<T>* node) {
        while (node->parent != nullptr) {
            std::swap(node->value, node->parent->value);
            node = node->parent;
        }
        return removeRoot(node);
    }

private:
    HeapNode<T>* head;
    int count;

    void deleteTrees(HeapNode<T>* node) {
        while (node != nullptr) {
            HeapNode<T>* next = node->sibling;
            deleteTrees(node->child);
            delete node;
            node = next;
        }
    }

    HeapNode<T>* findMinRoot() {
        HeapNode<T>* best = head;
        for (HeapNode<T>* r = head->sibling; r != nullptr; r = r->sibling) {
            if (r->value < best->value) best = r;
        }
        return best;
    }

    HeapNode<T>* joinRootLists(HeapNode<T>* a, HeapNode<T>* b) {
        HeapNode<T>* first = nullptr;
        HeapNode<T>* last = nullptr;

        while (a != nullptr && b != nullptr) {
            HeapNode<T>* smaller;
            if (a->order <= b->order) {
                smaller = a;
                a = a->sibling;
            } else {
                smaller = b;
                b = b->sibling;
            }
            if (first == nullptr) first = smaller;
            else last->sibling = smaller;
            last = smaller;
        }

        HeapNode<T>* rest;
        if (a != nullptr) rest = a;
        else rest = b;
        if (first == nullptr) first = rest;
        else last->sibling = rest;
        return first;
    }

    void link(HeapNode<T>* child, HeapNode<T>* parent) {
        child->parent = parent;
        child->sibling = parent->child;
        parent->child = child;
        parent->order++;
    }
//youssef Abdelatty 2025/11120
    T removeRoot(HeapNode<T>* root) {
        if (head == root) {
            head = root->sibling;
        } else {
            HeapNode<T>* prev = head;
            while (prev->sibling != root) prev = prev->sibling;
            prev->sibling = root->sibling;
        }

        BinomialHeap children;
        HeapNode<T>* c = root->child;
        while (c != nullptr) {
            HeapNode<T>* next = c->sibling;
            c->parent = nullptr;
            c->sibling = children.head;
            children.head = c;
            c = next;
        }

        int treeSize = 1;
        for (int i = 0; i < root->order; i++) treeSize = treeSize * 2;
        children.count = treeSize - 1;
        count = count - treeSize;

        T value = root->value;
        delete root;
        merge(children);
        return value;
    }

    HeapNode<T>* findIn(HeapNode<T>* node, T target) {
        while (node != nullptr) {
            if (node->value == target) return node;
            HeapNode<T>* found = findIn(node->child, target);
            if (found != nullptr) return found;
            node = node->sibling;
        }
        return nullptr;
    }
};
