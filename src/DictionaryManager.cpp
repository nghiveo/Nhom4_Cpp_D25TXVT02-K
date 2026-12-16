#include "../include/DictionaryManager.h"
#include "../include/StringUtils.h"
#include <algorithm>

namespace {

size_t countSpaces(const std::string& s) {
    return static_cast<size_t>(std::count(s.begin(), s.end(), ' '));
}

bool isBetterCandidate(const Word* candidate, int candidateRank, const Word* existing, int existingRank) {
    if (candidate == nullptr) {
        return false;
    }
    if (existing == nullptr) {
        return true;
    }
    if (candidateRank != existingRank) {
        return candidateRank < existingRank;
    }
    const std::string& candEn = candidate->getEnglish();
    const std::string& existEn = existing->getEnglish();
    size_t candSpaces = countSpaces(candEn);
    size_t existSpaces = countSpaces(existEn);
    if (candSpaces != existSpaces) {
        return candSpaces < existSpaces;
    }
    return candEn.size() < existEn.size();
}

std::string stripParentheticals(const std::string& token) {
    std::string s = StringUtils::trim(token);

    while (!s.empty() && s.front() == '(') {
        int depth = 0;
        size_t closePos = std::string::npos;
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '(') {
                ++depth;
            } else if (s[i] == ')') {
                --depth;
                if (depth == 0) {
                    closePos = i;
                    break;
                }
            }
        }
        if (closePos == std::string::npos) {
            break;
        }
        s = StringUtils::trim(s.substr(closePos + 1));
    }

    while (!s.empty() && s.back() == ')') {
        int depth = 0;
        size_t openPos = std::string::npos;
        for (size_t i = s.size(); i > 0; --i) {
            size_t idx = i - 1;
            if (s[idx] == ')') {
                ++depth;
            } else if (s[idx] == '(') {
                --depth;
                if (depth == 0) {
                    openPos = idx;
                    break;
                }
            }
        }
        if (openPos == std::string::npos || openPos == 0) {
            break;
        }
        s = StringUtils::trim(s.substr(0, openPos));
    }

    return s;
}

std::string stripClassifier(const std::string& lowerToken) {
    static const std::vector<std::string> kPrefixes = {
        "con ", "cái ", "chiếc ", "sự ", "việc ", "cuộc ", "quả ", "cây ", "tính ",
        "nỗi ", "cuốn ", "quyển ", "tờ ", "bức ", "ngôi ", "căn ", "lời "
    };

    for (const std::string& prefix : kPrefixes) {
        if (lowerToken.size() >= prefix.size() + 2 &&
            lowerToken.compare(0, prefix.size(), prefix) == 0) {
            return StringUtils::trim(lowerToken.substr(prefix.size()));
        }
    }
    return "";
}

} // namespace

DictionaryManager::DictionaryManager() {}
DictionaryManager::~DictionaryManager() {
    clearAll();
}
void DictionaryManager::clearAll() {
    for (Word* w : wordList) {
        delete w;
    }
    wordList.clear();
    englishIndex.clear();
    vietnameseIndex.clear();
    synonymGraph.clear();
    aliasIndex.clear();
    aliasNoToneIndex.clear();
}

void DictionaryManager::indexVietnameseKey(const std::string& key, Word* w, int rank) {
    if (key.empty() || w == nullptr) {
        return;
    }
    auto it = vietnameseIndex.find(key);
    if (it == vietnameseIndex.end()) {
        vietnameseIndex.emplace(key, std::make_pair(w, rank));
    } else if (isBetterCandidate(w, rank, it->second.first, it->second.second)) {
        it->second = std::make_pair(w, rank);
    }
}

void DictionaryManager::indexSingleWord(Word* w) {
    if (w == nullptr) {
        return;
    }

    std::string enKey = StringUtils::toLower(w->getEnglish());
    if (!enKey.empty()) {
        englishIndex[enKey] = w;
    }

    std::string viRaw = w->getVietnamese();
    std::replace(viRaw.begin(), viRaw.end(), ';', ',');
    std::vector<std::string> meanings = StringUtils::split(viRaw, ',');

    for (size_t i = 0; i < meanings.size(); ++i) {
        int baseRank = static_cast<int>(std::min<size_t>(i, 100)) * 4;
        std::string lower = StringUtils::toLower(meanings[i]);
        if (lower.empty()) {
            continue;
        }

        indexVietnameseKey(lower, w, baseRank);
        indexVietnameseKey(StringUtils::removeVietnameseTones(lower), w, baseRank + 1);

        std::string stripped = stripParentheticals(lower);
        if (!stripped.empty() && stripped != lower) {
            indexVietnameseKey(stripped, w, baseRank + 2);
            indexVietnameseKey(StringUtils::removeVietnameseTones(stripped), w, baseRank + 3);
        }

        const std::string& baseForClassifier = stripped.empty() ? lower : stripped;
        std::string core = stripClassifier(baseForClassifier);
        if (!core.empty()) {
            indexVietnameseKey(core, w, baseRank + 2);
            indexVietnameseKey(StringUtils::removeVietnameseTones(core), w, baseRank + 3);
        }
    }

    const std::vector<std::string>& syns = w->getSynonyms();
    for (const std::string& s : syns) {
        std::string synKey = StringUtils::toLower(s);
        if (!synKey.empty()) {
            auto& bucket = synonymGraph[synKey];
            if (std::find(bucket.begin(), bucket.end(), w) == bucket.end()) {
                bucket.push_back(w);
            }
        }
    }
}

void DictionaryManager::rebuildIndices() {
    englishIndex.clear();
    vietnameseIndex.clear();
    synonymGraph.clear();

    for (Word* w : wordList) {
        indexSingleWord(w);
    }
}

void DictionaryManager::refreshIndices() {
    rebuildIndices();
}

bool DictionaryManager::addWord(Word* newWord) {
    if (newWord == nullptr) {
        return false;
    }
    std::string key = StringUtils::toLower(newWord->getEnglish());
    if (key.empty() || englishIndex.find(key) != englishIndex.end()) {
        delete newWord;
        return false;
    }
    wordList.push_back(newWord);
    indexSingleWord(newWord);
    return true;
}

bool DictionaryManager::removeWordByEnglish(const std::string& englishWord) {
    std::string key = StringUtils::toLower(englishWord);
    auto it = englishIndex.find(key);
    if (it == englishIndex.end()) {
        return false;
    }
    Word* target = it->second;
    wordList.erase(std::remove(wordList.begin(), wordList.end(), target), wordList.end());
    delete target;
    rebuildIndices();
    return true;
}

Word* DictionaryManager::findExactEnglish(const std::string& englishKey) const {
    std::string key = StringUtils::toLower(englishKey);
    if (key.empty()) {
        return nullptr;
    }
    auto it = englishIndex.find(key);
    if (it != englishIndex.end()) {
        return it->second;
    }
    return nullptr;
}

Word* DictionaryManager::resolveAlias(const std::string& query) const {
    std::string lowerQ = StringUtils::toLower(query);
    if (lowerQ.empty()) {
        return nullptr;
    }
    auto it = aliasIndex.find(lowerQ);
    if (it != aliasIndex.end()) {
        return findExactEnglish(it->second);
    }
    std::string noToneQ = StringUtils::removeVietnameseTones(query);
    if (!noToneQ.empty()) {
        auto itNoTone = aliasNoToneIndex.find(noToneQ);
        if (itNoTone != aliasNoToneIndex.end()) {
            return findExactEnglish(itNoTone->second);
        }
    }
    return nullptr;
}

Word* DictionaryManager::lookupEnglishExact(const std::string& englishKey) {
    Word* found = findExactEnglish(englishKey);
    if (found == nullptr) {
        found = resolveAlias(englishKey);
    }
    if (found != nullptr) {
        recordLookupHistory("[EN->VI] " + StringUtils::trim(englishKey) +
                            " => " + found->getEnglish() + ": " + found->getVietnamese());
    }
    return found;
}

Word* DictionaryManager::lookupVietnameseExact(const std::string& vietnameseKey) {
    std::string lowerK = StringUtils::toLower(vietnameseKey);
    if (lowerK.empty()) {
        return nullptr;
    }

    Word* found = nullptr;
    auto it = vietnameseIndex.find(lowerK);
    if (it != vietnameseIndex.end()) {
        found = it->second.first;
    } else {
        std::string noToneK = StringUtils::removeVietnameseTones(vietnameseKey);
        auto itNoTone = vietnameseIndex.find(noToneK);
        if (itNoTone != vietnameseIndex.end()) {
            found = itNoTone->second.first;
        } else {
            found = resolveAlias(vietnameseKey);
        }
    }

    if (found != nullptr) {
        recordLookupHistory("[VI->EN] " + StringUtils::trim(vietnameseKey) +
                            " => " + found->getEnglish());
    }
    return found;
}

std::vector<Word*> DictionaryManager::searchEnglish(const std::string& query) {
    std::vector<Word*> results;
    std::string q = StringUtils::toLower(query);
    if (q.empty()) {
        return results;
    }

    auto addResult = [&results](Word* w) {
        if (w != nullptr && results.size() < 25 &&
            std::find(results.begin(), results.end(), w) == results.end()) {
            results.push_back(w);
        }
    };

    Word* exact = findExactEnglish(q);
    if (exact != nullptr) {
        addResult(exact);
    } else {
        addResult(resolveAlias(query));
    }

    for (auto it = englishIndex.lower_bound(q); it != englishIndex.end() && results.size() < 25; ++it) {
        if (it->first.rfind(q, 0) != 0) {
            break;
        }
        addResult(it->second);
    }

    for (Word* w : wordList) {
        if (results.size() >= 25) {
            break;
        }
        if (StringUtils::matchesWordOrPrefix(w->getEnglish(), q)) {
            addResult(w);
        }
    }

    if (q.size() >= 3) {
        for (Word* w : wordList) {
            if (results.size() >= 25) {
                break;
            }
            std::string enLower = StringUtils::toLower(w->getEnglish());
            if (enLower.find(q) != std::string::npos) {
                addResult(w);
            }
        }
    }

    if (!results.empty()) {
        recordLookupHistory("[EN Search] \"" + query + "\" (" +
                            std::to_string(results.size()) + " kết quả / results)");
    }
    return results;
}

std::vector<Word*> DictionaryManager::searchVietnamese(const std::string& query) {
    std::vector<Word*> results;
    std::string q = StringUtils::toLower(query);
    if (q.empty()) {
        return results;
    }
    std::string qNoTone = StringUtils::removeVietnameseTones(query);

    auto addResult = [&results](Word* w) {
        if (w != nullptr && results.size() < 25 &&
            std::find(results.begin(), results.end(), w) == results.end()) {
            results.push_back(w);
        }
    };

    auto it = vietnameseIndex.find(q);
    if (it != vietnameseIndex.end()) {
        addResult(it->second.first);
    } else {
        auto itNoTone = vietnameseIndex.find(qNoTone);
        if (itNoTone != vietnameseIndex.end()) {
            addResult(itNoTone->second.first);
        }
    }
    addResult(resolveAlias(query));

    for (Word* w : wordList) {
        if (results.size() >= 25) {
            break;
        }
        if (StringUtils::matchesWordOrPrefix(w->getVietnamese(), q)) {
            addResult(w);
        }
    }

    for (Word* w : wordList) {
        if (results.size() >= 25) {
            break;
        }
        if (StringUtils::matchesWordOrPrefix(StringUtils::removeVietnameseTones(w->getVietnamese()), qNoTone)) {
            addResult(w);
        }
    }

    if (q.size() >= 3) {
        for (Word* w : wordList) {
            if (results.size() >= 25) {
                break;
            }
            std::string viNoTone = StringUtils::removeVietnameseTones(w->getVietnamese());
            if (viNoTone.find(qNoTone) != std::string::npos) {
                addResult(w);
            }
        }
    }

    if (!results.empty()) {
        recordLookupHistory("[VI Search] \"" + query + "\" (" +
                            std::to_string(results.size()) + " kết quả / results)");
    }
    return results;
}

std::vector<Word*> DictionaryManager::searchBySynonym(const std::string& synonymQuery) const {
    std::string key = StringUtils::toLower(synonymQuery);
    if (key.empty()) {
        return {};
    }
    auto it = synonymGraph.find(key);
    if (it != synonymGraph.end()) {
        return it->second;
    }
    return {};
}

bool DictionaryManager::linkSynonyms(const std::string& wordA, const std::string& wordB) {
    std::string keyA = StringUtils::toLower(wordA);
    std::string keyB = StringUtils::toLower(wordB);
    if (keyA.empty() || keyB.empty() || keyA == keyB) {
        return false;
    }

    auto itA = englishIndex.find(keyA);
    if (itA == englishIndex.end()) {
        return false;
    }

    Word* ptrA = itA->second;
    ptrA->addSynonym(StringUtils::trim(wordB));

    auto itB = englishIndex.find(keyB);
    if (itB != englishIndex.end()) {
        itB->second->addSynonym(ptrA->getEnglish());
    }

    rebuildIndices();
    return true;
}

bool DictionaryManager::addAlias(const std::string& alias, const std::string& englishHeadword) {
    std::string aliasKey = StringUtils::toLower(alias);
    std::string targetKey = StringUtils::toLower(englishHeadword);
    if (aliasKey.empty() || targetKey.empty() || aliasKey == targetKey) {
        return false;
    }
    if (englishIndex.find(targetKey) == englishIndex.end()) {
        return false;
    }

    std::string trimmedHeadword = StringUtils::trim(englishHeadword);
    aliasIndex[aliasKey] = trimmedHeadword;
    std::string noToneAlias = StringUtils::removeVietnameseTones(alias);
    if (!noToneAlias.empty()) {
        aliasNoToneIndex[noToneAlias] = trimmedHeadword;
    }
    return true;
}

const std::map<std::string, std::string>& DictionaryManager::getAliases() const {
    return aliasIndex;
}

const std::vector<Word*>& DictionaryManager::getAllWords() const {
    return wordList;
}

std::vector<Word*> DictionaryManager::getWordsByCategory(const std::string& categoryCode) const {
    std::vector<Word*> results;
    std::string targetCat = StringUtils::toLower(categoryCode);
    for (Word* w : wordList) {
        if (w != nullptr && StringUtils::toLower(w->getCategoryCode()) == targetCat) {
            results.push_back(w);
        }
    }
    return results;
}

std::vector<Word*> DictionaryManager::getWordsByLeitnerBox(int boxNumber) const {
    std::vector<Word*> results;
    for (Word* w : wordList) {
        if (w != nullptr && w->getLeitnerBox() == boxNumber) {
            results.push_back(w);
        }
    }
    return results;
}

std::vector<Word*> DictionaryManager::getWordsBySource(WordSource source) const {
    std::vector<Word*> results;
    for (Word* w : wordList) {
        if (w != nullptr && w->getSource() == source) {
            results.push_back(w);
        }
    }
    return results;
}

size_t DictionaryManager::countBySource(WordSource source) const {
    return static_cast<size_t>(std::count_if(
        wordList.begin(), wordList.end(),
        [source](const Word* w) {
            return w != nullptr && w->getSource() == source;
        }
    ));
}

void DictionaryManager::recordLookupHistory(const std::string& queryDisplay) {
    if (!queryDisplay.empty()) {
        lookupHistory.push(queryDisplay);
    }
}

std::vector<std::string> DictionaryManager::getRecentLookupHistory(size_t maxCount) const {
    std::vector<std::string> results;
    if (maxCount == 0) {
        return results;
    }
    std::stack<std::string> temp = lookupHistory;
    while (!temp.empty() && results.size() < maxCount) {
        results.push_back(temp.top());
        temp.pop();
    }
    return results;
}

void DictionaryManager::clearLookupHistory() {
    while (!lookupHistory.empty()) {
        lookupHistory.pop();
    }
}

size_t DictionaryManager::getTotalWordCount() const {
    return wordList.size();
}
