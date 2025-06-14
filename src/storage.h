#pragma once

#include <string>
#include <unordered_map>
#include <shared_mutex>

// Simple in-memory document storage backing the index.
class InMemoryStorage {
public:
    void put(const std::string& document_id, const std::string& content);

    bool get(const std::string& document_id, std::string& out_content) const;

private:
    std::unordered_map<std::string, std::string> docs_;
    mutable std::shared_mutex mutex_;
};


