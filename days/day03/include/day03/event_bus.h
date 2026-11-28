#pragma once
// Day 3 -- Challenge: A Thread-Safe Event Bus (Observer, again)
//
// Day 1 left a question to write down: "What happens if an observer
// subscribes at the exact moment the publisher is notifying?" This is
// Day 1's publisher, made safe for many threads -- and for callbacks
// that call back into the bus.
//
//   subscribe(callback)  register a callback. Returns a new id (> 0);
//                        no two calls ever return the same id.
//   unsubscribe(id)      remove that subscriber. Returns false if the id
//                        is unknown or was already removed.
//   publish(event)       call every subscriber with `event`, on the
//                        calling thread, before returning. Returns how
//                        many callbacks were called.
//   subscriberCount()    how many subscribers are registered right now.
//
// Rules:
//
//   1. Order: a publish calls subscribers in the order they subscribed.
//   2. Snapshot: a publish calls exactly the subscribers registered at
//      the moment it starts. Changes made while it runs -- by another
//      thread, or by a callback -- only affect later publishes: a
//      subscriber added mid-publish is not called by it, and one removed
//      mid-publish is still called by it.
//   3. Callbacks may use the bus: a callback can call subscribe,
//      unsubscribe, or publish on the same bus without deadlocking --
//      like the slides' Welcomer, which subscribes from update().
//   4. Never run a callback while holding your lock. A callback is
//      someone else's code -- it may be slow, or wait for another thread
//      that needs the bus. Other threads must be able to use the bus
//      while a callback runs.
//
// Every method may be called by many threads at the same time.

#include <cstddef>
#include <functional>
#include <string>
#include <vector>
#include <mutex>
#include <utility>

class EventBus {
public:
    using Callback = std::function<void(const std::string& event)>;

    long long subscribe(Callback callback) {
        std::lock_guard lock(mutex_);

        long long id = nextID_++;

        subscribers_.push_back({id, std::move(callback)});

        return id;
    }

    bool unsubscribe(long long id) {
        std::lock_guard lock(mutex_);

        auto it = std::find_if(subscribers_.begin(), subscribers_.end(),
            [id] (const auto& subscriber) {
                return subscriber.first == id;
            });

        if (it == subscribers_.end()) {
            return false;
        }

        subscribers_.erase(it);
        return true;
    }

    std::size_t publish(const std::string& event) {
        std::vector<std::pair<long long, Callback> > snapshot;

        {
            std::lock_guard lock(mutex_);
             snapshot = subscribers_;
        }

        for (const auto& subscriber : snapshot) {
            subscriber.second(event);
        }

        return snapshot.size();
    }

    std::size_t subscriberCount() const {
        std::lock_guard lock(mutex_);
        return subscribers_.size();
    }

private:
    std::vector<std::pair<long long, Callback>> subscribers_;
    mutable std::mutex mutex_;
    long long nextID_ = 1;
};
