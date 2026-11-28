#pragma once
// Day 2 -- Challenge: Interval Booker
//
// A booking calendar. A booking takes the time interval [start, end):
// `start` is included, `end` is not. So [0,10) and [10,20) do NOT
// overlap -- one ends exactly where the other starts.
//
// The one rule that must always hold: no two recorded bookings overlap.
//
//   book(start, end)          if the interval overlaps no existing
//                             booking, record it and return true.
//                             Otherwise return false and change nothing.
//                             start must be < end; if not, throw
//                             std::invalid_argument.
//   cancel(start, end)        remove a booking. Only an EXACT match
//                             counts: the same start and the same end.
//                             Returns whether a booking was removed.
//   firstFree(from, duration) find the earliest time a booking of length
//                             `duration` could start: the smallest
//                             start >= from such that
//                             [start, start + duration) overlaps no
//                             existing booking. duration must be > 0; if
//                             not, throw std::invalid_argument.
//   count()                   how many bookings are recorded.

#include <cstddef>
#include <stdexcept>
#include <vector>
#include <utility>
#include <algorithm>

class IntervalBooker {
public:
    bool book(long long start, long long end) {
        if (start >= end) {
            throw std::invalid_argument("Invalid interval");
        }

        auto it = std::lower_bound(
            bookings.begin(), bookings.end(), start,
            [](const auto& booking, long long value) {
                return booking.first < value;
            }
        );

        // Check next booking
        if (it != bookings.end() && it->first < end) {
            return false;
        }

        // Check previous booking
        if (it != bookings.begin() &&
            std::prev(it)->second > start) {
            return false;
            }

        bookings.insert(it, {start, end});
        return true;
    }

    bool cancel(long long start, long long end) {
        auto it = std::find(
            bookings.begin(),
            bookings.end(),
            std::make_pair(start, end)
        );

        if (it == bookings.end()) {
            return false;
        }

        bookings.erase(it);
        return true;
    }

    long long firstFree(long long from, long long duration) const {
        if (duration <= 0) {
            throw std::invalid_argument("Duration must be positive");
        }

        long long candidate = from;

        for (const auto& booking : bookings) {
            if (candidate + duration <= booking.first) {
                return candidate;
            }

            if (candidate < booking.second) {
                candidate = booking.second;
            }
        }

        return candidate;
    }

    std::size_t count() const {
        return bookings.size();
    }

private:
    std::vector<std::pair<long long, long long>> bookings;
};
