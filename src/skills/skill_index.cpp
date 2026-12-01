// src/skills/skill_index.cpp — YOU IMPLEMENT. Spec §6.3.

#include "skills/skill_index.h"
#include "util/min_heap.h"
#include "util/text.h"

//Add words to the index
void SkillIndex::add(std::size_t doc_id, std::string_view text) {
    auto words = unique_tokens(text);

    for(std::size_t i = 0; i < words.size(); i++){
        postings_[words[i]].push_back(doc_id);
    }
}
//Find where it contains a word
const std::vector<std::size_t>* SkillIndex::postings(std::string_view word) const {
    auto it = postings_.find(std::string(word));

    if(it == postings_.end()){
        return nullptr;
    }
    return &it->second;
}

std::size_t SkillIndex::word_count() const noexcept {
    return postings_.size();
}

 //Compare scores
    bool compare(const std::pair<std::size_t, std::size_t>& a, const std::pair<std::size_t, std::size_t>& b){
        if(a.first == b.first){
            return a.second > b.second;
        }
        return a.first < b.first;
    }

//Search for a match
std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const {
    std::vector<std::size_t> result;

    if (k == 0){
        return result;
    }
    auto words = unique_tokens(query);
    std::unordered_map<std::size_t, std::size_t> score;

    for(std::size_t i = 0; i < words.size(); i++){
        auto docs = postings(words[i]);

        if(docs != nullptr){
            for(std::size_t j = 0; j < docs->size(); j++){
                score[(*docs)[j]]++;
            }
        }
    }
    std::vector<std::pair<std::size_t, std::size_t>> ranked;

    for(const auto& entry : score){
        ranked.push_back({entry.second, entry.first});
    }
    auto best = top_k(ranked, k, compare);

    for(std::size_t i = 0; i < best.size(); i++){
        result.push_back(best[i].second);
    }
    return result;
}
