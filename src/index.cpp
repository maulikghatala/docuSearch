#include "index.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <unordered_map>
#include <sstream>

namespace {

constexpr std::size_t kChunkSize = 512; // characters

std::vector<Chunk> chunk_document(const std::string& document_id, const std::string& content) {
    std::vector<Chunk> chunks;
    std::size_t start = 0;
    std::size_t idx = 0;
    while (start < content.size()) {
        std::size_t len = std::min(kChunkSize, content.size() - start);
        Chunk c;
        c.document_id = document_id;
        c.chunk_id = document_id + ":" + std::to_string(idx++);
        c.text = content.substr(start, len);
        chunks.push_back(std::move(c));
        start += len;
    }
    return chunks;
}

std::unordered_map<std::string, double> term_frequencies(const std::vector<std::string>& tokens) {
    std::unordered_map<std::string, double> tf;
    for (const auto& t : tokens) {
        tf[t] += 1.0;
    }
    const double n = static_cast<double>(tokens.size());
    if (n == 0.0) {
        return tf;
    }
    for (auto& kv : tf) {
        kv.second /= n;
    }
    return tf;
}

std::vector<double> to_vector(const std::unordered_map<std::string, double>& tf,
                              const std::vector<std::string>& vocab) {
    std::vector<double> v;
    v.reserve(vocab.size());
    for (const auto& term : vocab) {
        auto it = tf.find(term);
        v.push_back(it == tf.end() ? 0.0 : it->second);
    }
    return v;
}

} // namespace

void InMemoryIndex::add_document(const std::string& document_id, const std::string& content) {
    auto new_chunks = chunk_document(document_id, content);
    std::unique_lock lock(mutex_);
    chunks_.insert(chunks_.end(),
                   std::make_move_iterator(new_chunks.begin()),
                   std::make_move_iterator(new_chunks.end()));
}

std::vector<ScoredChunk> InMemoryIndex::query(const std::string& query, int top_k) const {
    if (top_k <= 0) {
        return {};
    }

    std::shared_lock lock(mutex_);
    if (chunks_.empty()) {
        return {};
    }

    auto query_tokens = tokenize(query);
    auto query_tf = term_frequencies(query_tokens);

    std::vector<ScoredChunk> results;
    results.reserve(chunks_.size());

    for (const auto& c : chunks_) {
        auto tokens = tokenize(c.text);
        auto tf = term_frequencies(tokens);

        // Build vocab as union of query and chunk terms.
        std::vector<std::string> vocab;
        vocab.reserve(query_tf.size() + tf.size());
        for (const auto& kv : query_tf) vocab.push_back(kv.first);
        for (const auto& kv : tf) vocab.push_back(kv.first);
        std::sort(vocab.begin(), vocab.end());
        vocab.erase(std::unique(vocab.begin(), vocab.end()), vocab.end());

        auto q_vec = to_vector(query_tf, vocab);
        auto d_vec = to_vector(tf, vocab);
        double score = cosine_similarity(q_vec, d_vec);

        if (score > 0.0) {
            results.push_back(ScoredChunk{c, score});
        }
    }

    std::sort(results.begin(), results.end(),
              [](const ScoredChunk& a, const ScoredChunk& b) {
                  return a.score > b.score;
              });

    if (static_cast<int>(results.size()) > top_k) {
        results.resize(top_k);
    }
    return results;
}

std::vector<std::string> InMemoryIndex::tokenize(const std::string& text) {
    std::vector<std::string> tokens;
    std::string current;
    current.reserve(32);
    for (char ch : text) {
        if (std::isalnum(static_cast<unsigned char>(ch))) {
            current.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
        } else if (!current.empty()) {
            tokens.push_back(current);
            current.clear();
        }
    }
    if (!current.empty()) {
        tokens.push_back(current);
    }
    return tokens;
}

double InMemoryIndex::cosine_similarity(const std::vector<double>& a,
                                        const std::vector<double>& b) {
    if (a.size() != b.size() || a.empty()) {
        return 0.0;
    }
    double dot = 0.0;
    double na = 0.0;
    double nb = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        dot += a[i] * b[i];
        na += a[i] * a[i];
        nb += b[i] * b[i];
    }
    if (na == 0.0 || nb == 0.0) {
        return 0.0;
    }
    return dot / (std::sqrt(na) * std::sqrt(nb));
}


