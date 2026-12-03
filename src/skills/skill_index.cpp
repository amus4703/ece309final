#include "skills/skill_index.h"
#include "util/min_heap.h"
#include "util/text.h"

#include <utility>

void SkillIndex::add(std::size_t doc_id, std::string_view text) {
    for (const std::string& word : unique_tokens(text)) {
        postings_[word].push_back(doc_id);
    }
}

const std::vector<std::size_t>* SkillIndex::postings(std::string_view word) const {
    const auto match = postings_.find(std::string(word));
    return match == postings_.end() ? nullptr : &match->second;
}

std::size_t SkillIndex::word_count() const noexcept {
    return postings_.size();
}

std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const {
    if (k == 0) return {};

    std::unordered_map<std::size_t, std::size_t> scores;
    for (const std::string& word : unique_tokens(query)) {
        if (const auto* ids = postings(word)) {
            for (std::size_t id : *ids) {
                ++scores[id];
            }
        }
    }

    using Hit = std::pair<std::size_t, std::size_t>;  // (document ID, score)
    const auto worse = [](const Hit& a, const Hit& b) {
        if (a.second != b.second) return a.second < b.second;
        return a.first > b.first;
    };

    const std::vector<Hit> hits(scores.begin(), scores.end());
    const auto best = top_k(hits, k, worse);

    std::vector<std::size_t> result;
    result.reserve(best.size());
    for (const Hit& hit : best) {
        result.push_back(hit.first);
    }
    return result;
}