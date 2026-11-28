#pragma once
// Day 2 -- Contracts & Invariants
//
// A stack of ints with a fixed capacity, given once in the constructor.
// The stack must protect its own rules:
//
//   - push(v): only allowed when the stack is not full. If it is already
//     full, throw std::runtime_error and do not change anything.
//   - pop(): only allowed when the stack is not empty. If it is empty,
//     throw std::runtime_error. Otherwise remove and return the top value.
//   - top(): same rule as pop(), but the value stays on the stack.
//   - full(), empty(), size(): report the current state.
//
// At any moment between calls, 0 <= size() <= capacity must hold.

#include <cstddef>
#include <stdexcept>
#include <vector>

class BoundedStack {
public:
    explicit BoundedStack(std::size_t capacity) : capacity_(capacity) {
    }

    bool full() const {
        return elements.size() == capacity_;
    }

    bool empty() const {
        return elements.empty();
    }

    std::size_t size() const {
        return elements.size();
    }

    void push(int v) {
        if (full()) {
            throw std::runtime_error("Stack is full");
        }

        elements.push_back(v);
    }

    int pop() {
        if (empty()) {
            throw std::runtime_error("Stack is empty");
        }

        int value = elements.back();
        elements.pop_back();

        return value;
    }

    int top() const {
        if (empty()) {
            throw std::runtime_error("Stack is empty");
        }

        return elements.back();
    }

private:
    std::vector<int> elements;
    std::size_t capacity_;
};
