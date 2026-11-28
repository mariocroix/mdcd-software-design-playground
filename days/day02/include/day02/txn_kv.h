#pragma once
// Day 2 -- Challenge: Transactional Key-Value Store
//
// A key-value store (string -> string) with transactions. A transaction
// can be opened inside another transaction (they nest).
//
//   set(key, value)   store a value. If a transaction is open, the change
//                     belongs to that transaction; otherwise it is applied
//                     directly to the store.
//   get(key)          the value visible right now, or std::nullopt if the
//                     key does not exist. Changes made inside an open
//                     transaction are visible immediately.
//   erase(key)        delete the key. Returns true if the key was visible
//                     before the call. A delete made inside a transaction
//                     also belongs to that transaction.
//   begin()           open a new transaction.
//   commit()          take everything the innermost transaction changed --
//                     writes AND deletes -- and move it into the
//                     transaction one level out (or into the store itself
//                     if there is no outer transaction). Returns false if
//                     no transaction is open.
//   rollback()        throw away everything the innermost transaction
//                     changed. Returns false if no transaction is open.

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class TxnKV {
public:
    void set(const std::string& key, const std::string& value) {
        if (transactions.empty()) {
            store[key] = value;
        } else {
            transactions.back()[key] = value;
        }
    }

    std::optional<std::string> get(const std::string& key) const {
        for (auto it = transactions.rbegin(); it != transactions.rend(); ++it) {
            auto change = it->find(key);

            if (change != it->end()) {
                return change->second;
            }
        }

        auto it = store.find(key);
        if (it == store.end()) {
            return std::nullopt;
        }

        return it->second;
    }

    bool erase(const std::string& key) {
        if (!get(key).has_value()) {
            return false;
        }

        if (transactions.empty()) {
            store.erase(key);
        } else {
            transactions.back()[key] = std::nullopt;
        }

        return true;
    }

    void begin() {
        transactions.emplace_back();
    }

    bool commit() {
        if (transactions.empty()) {
            return false;
        }

        auto changes = std::move(transactions.back());
        transactions.pop_back();

        if (transactions.empty()) {
            for (const auto& [key, value] : changes) {
                if (value.has_value()) {
                    store[key] = *value;
                } else {
                    store.erase(key);
                }
            }
        } else {
            for (auto& [key, value] : changes) {
                transactions.back()[key] = std::move(value);
            }
        }

        return true;
    }

    bool rollback() {
        if (transactions.empty()) {
            return false;
        }

        transactions.pop_back();
        return true;
    }

private:
    using Change = std::optional<std::string>;
    using Transaction = std::unordered_map<std::string, Change>;

    std::unordered_map<std::string, std::string> store;
    std::vector<Transaction> transactions;
};