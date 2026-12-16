#include "../include/GeminiWordStore.h"
#include "../include/StringUtils.h"
#include "../include/FileUtils.h"

GeminiWordStore::GeminiWordStore(const std::string& path)
    : filePath(path), lastError("") {}

std::string GeminiWordStore::getFilePath() const {
    return filePath;
}

std::string GeminiWordStore::getLastError() const {
    return lastError;
}

JsonValue GeminiWordStore::wordToJson(const Word* word) const {
    if (word == nullptr) {
        return JsonValue::makeObject();
    }

    JsonValue entry = JsonValue::makeObject();
    entry.set("type", JsonValue(word->getCategoryCode()));
    entry.set("english", JsonValue(word->getEnglish()));
    entry.set("vietnamese", JsonValue(word->getVietnamese()));
    entry.set("pronunciation", JsonValue(word->getPronunciation()));

    if (const auto* gw = dynamic_cast<const GeneralWord*>(word)) {
        entry.set("part_of_speech", JsonValue(gw->getPartOfSpeech()));
        entry.set("antonym", JsonValue(gw->getAntonym()));
    } else if (const auto* tt = dynamic_cast<const TechnicalTerm*>(word)) {
        entry.set("domain", JsonValue(tt->getDomainField()));
        entry.set("acronym", JsonValue(tt->getAcronym()));
    } else if (const auto* id = dynamic_cast<const Idiom*>(word)) {
        entry.set("literal_meaning", JsonValue(id->getLiteralMeaning()));
        entry.set("usage_context", JsonValue(id->getUsageContext()));
    }

    entry.set("example", JsonValue(word->getExampleSentence()));
    entry.set("example_vi", JsonValue(word->getExampleTranslation()));

    JsonValue synsArr = JsonValue::makeArray();
    for (const std::string& syn : word->getSynonyms()) {
        synsArr.push(JsonValue(syn));
    }
    entry.set("synonyms", synsArr);

    entry.set("leitner_box", JsonValue(word->getLeitnerBox()));
    entry.set("correct", JsonValue(word->getCorrectCount()));
    entry.set("attempts", JsonValue(word->getAttemptCount()));

    std::string key = StringUtils::toLower(word->getEnglish());
    auto it = lookupInfo.find(key);
    if (it != lookupInfo.end()) {
        entry.set("lookup", it->second);
    }

    return entry;
}
namespace {

std::string sanitizeField(const std::string& raw) {
    std::string trimmed = StringUtils::trim(raw);
    std::string cleaned;
    cleaned.reserve(trimmed.size());
    for (unsigned char ch : trimmed) {
        if (ch == '\r' || ch == '\n' || ch == '\t') {
            cleaned.push_back(' ');
        } else if (ch >= 0x20 || ch >= 0x80) {
            cleaned.push_back(static_cast<char>(ch));
        }
    }
    return StringUtils::trim(cleaned);
}

} // namespace
Word* GeminiWordStore::jsonToWord(const JsonValue& entry) {
    if (!entry.isObject()) {
        return nullptr;
    }

    std::string eng = sanitizeField(entry.get("english").asString(""));
    std::string vie = sanitizeField(entry.get("vietnamese").asString(""));
    if (eng.empty() || vie.empty()) {
        return nullptr;
    }

    std::string pron = entry.get("pronunciation").asString("");
    if (pron.empty()) {
        pron = "/.../";
    }

    std::string example = entry.get("example").asString("");
    std::string exampleVi = entry.get("example_vi").asString("");

    std::vector<std::string> synonyms;
    const JsonValue& synVal = entry.get("synonyms");
    if (synVal.isArray()) {
        for (const JsonValue& item : synVal.items()) {
            std::string s = sanitizeField(item.asString(""));
            if (!s.empty()) {
                synonyms.push_back(s);
            }
        }
    }

    int box = entry.get("leitner_box").asInt(1);
    int correct = entry.get("correct").asInt(0);
    int attempts = entry.get("attempts").asInt(0);

    std::string type = StringUtils::toLower(entry.get("type").asString("GENERAL"));

    Word* word = nullptr;
    if (type == "technical") {
        std::string domain = entry.get("domain").asString("");
        std::string acronym = entry.get("acronym").asString("");
        word = new TechnicalTerm(eng, vie, pron, example, domain, acronym, synonyms);
    } else if (type == "idiom") {
        std::string literal = entry.get("literal_meaning").asString("");
        std::string context = entry.get("usage_context").asString("");
        if (context.empty()) {
            context = "Daily Conversation";
        }
        word = new Idiom(eng, vie, pron, example, literal, context, synonyms);
    } else {
        std::string pos = entry.get("part_of_speech").asString("");
        std::string antonym = entry.get("antonym").asString("");
        word = new GeneralWord(eng, vie, pron, example, pos, antonym, synonyms);
    }

    if (word != nullptr) {
        word->setStudyStats(box, correct, attempts);
        word->setExampleTranslation(exampleVi);
        word->setSource(WordSource::GeminiAI);
    }

    return word;
}

int GeminiWordStore::load(DictionaryManager& manager) {
    lastError.clear();

    if (!FileUtils::exists(filePath)) {
        return 0;
    }

    std::string content;
    if (!FileUtils::readAllText(filePath, content)) {
        lastError = "Không đọc được file / Cannot read " + filePath;
        return -1;
    }

    if (StringUtils::trim(content).empty()) {
        return 0;
    }

    JsonValue root;
    std::string parseError;
    if (!JsonValue::parse(content, root, parseError) || !root.isObject()) {
        std::string backupPath = filePath + ".corrupt-" + FileUtils::currentLocalStamp() + ".bak";
        bool copied = FileUtils::copyFile(filePath, backupPath);
        lastError = "JSON không hợp lệ trong " + filePath +
                    (parseError.empty() ? "" : (" (" + parseError + ")")) +
                    (copied ? ("; đã sao lưu sang " + backupPath) : "; không thể tạo file sao lưu");
        return -1;
    }

    int added = 0;
    const JsonValue& wordsVal = root.get("words");
    if (wordsVal.isArray()) {
        for (const JsonValue& entry : wordsVal.items()) {
            Word* word = jsonToWord(entry);
            if (word != nullptr) {
                if (manager.addWord(word)) {
                    ++added;
                    if (entry.isObject() && entry.has("lookup") && entry.get("lookup").isObject()) {
                        std::string key = StringUtils::toLower(word->getEnglish());
                        lookupInfo[key] = entry.get("lookup");
                    }
                }
            }
        }
    }

    const JsonValue& aliasesVal = root.get("aliases");
    if (aliasesVal.isObject()) {
        for (const std::string& alias : aliasesVal.keys()) {
            std::string headword = aliasesVal.get(alias).asString("");
            if (!alias.empty() && !headword.empty()) {
                manager.addAlias(alias, headword);
            }
        }
    }

    return added;
}

bool GeminiWordStore::save(const DictionaryManager& manager) const {
    if (filePath.empty()) {
        return false;
    }

    JsonValue root = JsonValue::makeObject();
    root.set("app", JsonValue("Interactive Multi-Language Vocabulary System"));
    root.set("description", JsonValue("Gemini AI vocabulary cache and Leitner progress"));
    root.set("format_version", JsonValue(1));
    root.set("updated_at", JsonValue(FileUtils::currentUtcTimestamp()));

    JsonValue wordsArr = JsonValue::makeArray();
    for (const Word* w : manager.getAllWords()) {
        if (w != nullptr && w->isFromGemini()) {
            wordsArr.push(wordToJson(w));
        }
    }
    root.set("word_count", JsonValue(static_cast<int>(wordsArr.size())));
    root.set("words", wordsArr);

    JsonValue aliasesObj = JsonValue::makeObject();
    for (const auto& kv : manager.getAliases()) {
        const std::string& alias = kv.first;
        const std::string& headword = kv.second;
        if (!alias.empty() && !headword.empty() && manager.findExactEnglish(headword) != nullptr) {
            aliasesObj.set(alias, JsonValue(headword));
        }
    }
    root.set("aliases", aliasesObj);

    return FileUtils::writeAllTextAtomic(filePath, root.dump(2) + "\n");
}

void GeminiWordStore::recordLookup(const std::string& english, const std::string& query,
                                   const std::string& direction, const std::string& model) {
    std::string key = StringUtils::toLower(StringUtils::trim(english));
    if (key.empty()) {
        return;
    }

    JsonValue info = JsonValue::makeObject();
    info.set("query", JsonValue(StringUtils::trim(query)));
    info.set("direction", JsonValue(direction));
    info.set("model", JsonValue(model));
    info.set("created_at", JsonValue(FileUtils::currentUtcTimestamp()));

    lookupInfo[key] = info;
}

std::string GeminiWordStore::getLookupField(const std::string& english, const std::string& field) const {
    std::string key = StringUtils::toLower(StringUtils::trim(english));
    if (key.empty() || field.empty()) {
        return "";
    }

    auto it = lookupInfo.find(key);
    if (it == lookupInfo.end() || !it->second.isObject() || !it->second.has(field)) {
        return "";
    }

    return it->second.get(field).asString("");
}
