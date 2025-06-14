#include "storage.h"

void InMemoryStorage::put(const std::string& document_id, const std::string& content) {
    std::unique_lock lock(mutex_);
    docs_[document_id] = content;
}

bool InMemoryStorage::get(const std::string& document_id, std::string& out_content) const {
    std::shared_lock lock(mutex_);
    auto it = docs_.find(document_id);
    if (it == docs_.end()) {
        return false;
    }
    out_content = it->second;
    return true;
}


