#pragma once
// Day 3 -- Challenge: Compute Once per Key
//
// Day 1's Singleton had a line to remember:
//
//     if (instance == nullptr) instance = new Singleton();
//
// Two threads can both see nullptr, and both create an instance. This
// task is the same problem for many keys: a cache where the value for
// each key is computed at most once. It is also the slides' image cache,
// done right: each file is read once, and one slow read does not make
// every other thread wait.
//
//   get(key, compute)  if `key` already has a value, return it.
//                      Otherwise call compute() to make one, remember
//                      it, and return it.
//   size()             how many keys have a remembered value. A
//                      computation that is still running does not
//                      count yet.
//
// The rules that make it hard:
//
//   1. compute() runs AT MOST ONCE per key -- even when many threads ask
//      for the same missing key at the same moment. One of them runs
//      compute(); the others wait for it and return the same value.
//   2. Different keys never wait for each other: while compute() runs
//      for key "a", a get() for key "b" can run its own compute() at the
//      same time. So you cannot hold one lock while compute() runs.
//   3. If compute() throws, nothing is remembered for that key, and the
//      exception reaches the caller that ran compute(). Threads that were
//      waiting for that same computation get the same exception. The
//      next get() for that key calls compute() again.
//
// Every method may be called by many threads at the same time.

#include <condition_variable>
#include <exception>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <functional>

template <typename V>
class OnceCache {
public:
    V get(const std::string& key, const std::function<V()>& compute) {
        std::shared_ptr<Entry> entry;
        bool shouldCompute = false;

        // 1. Find an existing entry or create a new one.
        {
            std::lock_guard lock(mutex_);

            auto it = entries_.find(key);

            if (it == entries_.end()) {
                entry = std::make_shared<Entry>();
                entries_.emplace(key, entry);
                shouldCompute = true;
            } else {
                entry = it->second;
            }
        }

        // 2. Only the thread that created the entry computes the value.
        if (shouldCompute) {
            try {
                V result = compute();

                {
                    std::lock_guard lock(mutex_);

                    entry->value.emplace(std::move(result));
                    entry->ready = true;
                }

                // Wake up all threads waiting for this entry.
                entry->cv.notify_all();

            } catch (...) {
                {
                    std::lock_guard lock(mutex_);

                    entry->error = std::current_exception();
                    entry->ready = true;

                    // Remove the failed entry so a future get() can retry.
                    auto it = entries_.find(key);

                    if (it != entries_.end() && it->second == entry) {
                        entries_.erase(it);
                    }
                }

                // Wake up waiting threads so they receive the exception.
                entry->cv.notify_all();

                throw;
            }
        }

        // 3. Wait until the computation finishes.
        std::unique_lock lock(mutex_);

        entry->cv.wait(lock, [&] {
            return entry->ready;
        });

        // 4. If computation failed, rethrow its exception.
        if (entry->error) {
            std::rethrow_exception(entry->error);
        }

        // 5. Return the computed value.
        return *entry->value;
    }

    // Return the number of successfully computed keys.
    std::size_t size() const {
        std::lock_guard lock(mutex_);

        std::size_t result = 0;

        for (const auto& [key, entry] : entries_) {
            if (entry->ready && !entry->error) {
                ++result;
            }
        }

        return result;
    }

private:
    struct Entry {
        bool ready = false;
        std::optional<V> value;
        std::exception_ptr error;
        std::condition_variable cv;
    };

    std::unordered_map<std::string, std::shared_ptr<Entry>> entries_;

    mutable std::mutex mutex_;
};

