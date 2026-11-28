#pragma once
// Day 3 -- The bounded stack, shared
//
// Day 2's bounded stack, with one change: many threads use it at the
// same time. The contract is the same:
//
//   - push(v): only allowed when the stack is not full. If it is already
//     full, throw std::runtime_error and do not change anything.
//   - pop(): only allowed when the stack is not empty. If it is empty,
//     throw std::runtime_error. Otherwise remove and return the top value.
//   - top(): same rule as pop(), but the value stays on the stack.
//   - full(), empty(), size(): report the current state.
//
// Day 2 said: the invariant 0 <= size() <= capacity may be broken for a
// moment *inside* a method, as long as it is restored before the method
// returns. With two threads, another thread can arrive in exactly that
// moment. No thread may ever see or cause a half-done push or pop: no
// value lost, no value returned twice, no value made up.
//
// Even with every method locked, a caller who writes
//
//     if (!s.empty()) { int v = s.top(); s.pop(); ... }
//
// has an API race: another thread can run between the calls. So the
// stack also offers calls that check and act as ONE step:
//
//   - tryPush(v): if there is room, push v and return true. If the stack
//     is full, return false and change nothing. Never throws.
//   - tryPop(): if the stack is not empty, remove the top value and
//     return it. If it is empty, return std::nullopt. Never throws.

#include <cstddef>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <vector>

class BoundedStack {
public:
    explicit BoundedStack(std::size_t capacity) : capacity_(capacity) {
    }

    bool full() const {
        std::lock_guard lock(mutex_);
        return items_.size() == capacity_;
    }

    bool empty() const {
        std::lock_guard lock(mutex_);
        return items_.empty();
    }

    std::size_t size() const {
        std::lock_guard lock(mutex_);
        return items_.size();
    }

    void push(int v) {
        std::lock_guard lock(mutex_);

        if (items_.size() == capacity_) {
            throw std::runtime_error("Stack is full.");
        }

        items_.push_back(v);
    }

    int pop() {
        std::lock_guard lock(mutex_);

        if (items_.empty()) {
            throw std::runtime_error("Stack is empty.");
        }

        int last = items_.back();
        items_.pop_back();

        return last;
    }

    int top() const {
        std::lock_guard lock(mutex_);

        if (items_.empty()) {
            throw std::runtime_error("Stack is empty.");
        }

        return items_.back();
    }

    bool tryPush(int v) {
        std::lock_guard lock(mutex_);

        if (items_.size() == capacity_) {
            return false;
        }

        items_.push_back(v);

        return true;
    }

    std::optional<int> tryPop() {
        std::lock_guard lock(mutex_);

        if (items_.empty()) {
            return std::nullopt;
        }

        int last = items_.back();
        items_.pop_back();

        return last;
    }

private:
    std::vector<int> items_;
    std::size_t capacity_;
    mutable std::mutex mutex_;
};
