#pragma once
// Day 3 -- Challenge: Interval Booker, shared
//
// Day 2's interval booker, now used by many threads at the same time --
// many people booking one meeting room at once. Intervals are half-open,
// as on Day 2: [start, end) includes start but not end, so [0,10) and
// [10,20) do NOT overlap. The one rule that must always hold: no two
// recorded bookings overlap.
//
// On Day 2, booking "the first free slot" took two calls:
//
//     long long s = booker.firstFree(from, d);   // check
//     booker.book(s, s + d);                     // act
//
// That is check-then-act across two calls -- an API race: another
// thread can take the slot in between, even if each call is locked.
// This booker has operations that find and book as ONE step instead.
//
//   book(start, end)     if [start, end) overlaps no booking, record it
//                        and return true. Otherwise return false and
//                        change nothing. start must be < end; if not,
//                        throw std::invalid_argument.
//   cancel(start, end)   remove the booking with exactly this start and
//                        end. Returns whether a booking was removed.
//   bookFirstFree(from, duration)
//                        find the smallest start >= from such that
//                        [start, start + duration) overlaps no booking,
//                        book it, and return start -- as one step.
//                        duration must be > 0; if not, throw
//                        std::invalid_argument.
//   bookAll(intervals)   book every interval in the list, or none of
//                        them. If any one overlaps an existing booking or
//                        another interval in the same list, return false
//                        and change nothing. An empty list returns true.
//                        If any interval has start >= end, throw
//                        std::invalid_argument and change nothing.
//   bookings()           every booking, sorted by start.
//   count()              how many bookings are recorded.
//
// Every method may be called by many threads at the same time.

#include <mutex>
#include <algorithm>
#include <vector>

struct Interval {
    long long start;
    long long end;

    bool operator==(const Interval& o) const {
        return start == o.start && end == o.end;
    }
};

class ConcurrentBooker {
public:
    bool book(long long start, long long end) {
        if (start >= end) {
            throw std::invalid_argument("Invalid interval");
        }

        std::lock_guard lock(mutex_);

        Interval candidate{start, end};

        for (const auto& existing : intervals_) {
            if (overlaps(existing, candidate)) {
                return false;
            }
        }

        intervals_.push_back(candidate);

        std::sort(intervals_.begin(), intervals_.end(),
            [] (const Interval& a, const Interval& b) {
                    return a.start < b.start;
            });

        return true;
    }

    bool cancel(long long start, long long end) {
        std::lock_guard lock(mutex_);

        auto it = std::find_if(intervals_.begin(), intervals_.end(),
            [start, end] (const Interval& interval) {
                return interval.start == start && interval.end == end;
            });

        if (it == intervals_.end()) {
            return false;
        }

        intervals_.erase(it);
        return true;
    }

    long long bookFirstFree(long long from, long long duration) {
        if (duration <= 0)
            throw std::invalid_argument("Duration must be positive");

        std::lock_guard lock(mutex_);

        long long candidate = from;

        for (const auto& existing : intervals_) {
            if (candidate + duration <= existing.start)
                break;

            if (candidate < existing.end)
                candidate = existing.end;
        }

        intervals_.push_back({candidate, candidate + duration});

        std::sort(intervals_.begin(), intervals_.end(),
            [](const Interval& a, const Interval& b) {
                return a.start < b.start;
            });

        return candidate;
    }

    bool bookAll(const std::vector<Interval>& intervals) {
        std::lock_guard lock(mutex_);
        
        for (const auto& interval : intervals) {
            if (interval.start >= interval.end)
                throw std::invalid_argument("Invalid interval");
        }

        for (std::size_t i = 0; i < intervals.size(); ++i) {

            for (const auto& existing : intervals_) {
                if (overlaps(intervals[i], existing))
                    return false;
            }

            for (std::size_t j = i + 1; j < intervals.size(); ++j) {
                if (overlaps(intervals[i], intervals[j]))
                    return false;
            }
        }

        intervals_.insert(
            intervals_.end(),
            intervals.begin(),
            intervals.end()
        );

        std::sort(intervals_.begin(), intervals_.end(),
            [](const Interval& a, const Interval& b) {
                return a.start < b.start;
            });

        return true;
    }

    std::vector<Interval> bookings() const {
        std::lock_guard lock(mutex_);
        return intervals_;
    }

    std::size_t count() const {
        std::lock_guard lock(mutex_);
        return intervals_.size();
    }

    static bool overlaps(const Interval& a, const Interval& b) {
        return a.start < b.end && b.start < a.end;
    }

private:
    std::vector<Interval> intervals_;
    mutable std::mutex mutex_;
};
