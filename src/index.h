#pragma once

#include <string>
#include <vector>
#include <shared_mutex>

struct Chunk {
    std::string document_id;
    std::string chunk_id;
    std::string text;
};

struct ScoredChunk {
    Chunk chunk;
    double score;
};

// Simple in-memory index with bag-of-words cosine similarity.
class InMemoryIndex {
public:
    void add_document(const std::string& document_id, const std::string& content);

    std::vector<ScoredChunk> query(const std::string& query, int top_k) const;

private:
    std::vector<Chunk> chunks_;
    mutable std::shared_mutex mutex_;

    static std::vector<std::string> tokenize(const std::string& text);
    static double cosine_similarity(const std::vector<double>& a, const std::vector<double>& b);
};


