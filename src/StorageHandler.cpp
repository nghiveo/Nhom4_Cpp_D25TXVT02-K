#include "../include/StorageHandler.h"
#include "../include/StringUtils.h"
#include "../include/FileUtils.h"
#include "../include/SampleVocabulary.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <vector>
#include <filesystem>
#include <system_error>

StorageHandler::StorageHandler(const std::string& filePath)
    : defaultFilePath(filePath) {}

StorageHandler::~StorageHandler() {}

std::string StorageHandler::getDefaultFilePath() const {
    return defaultFilePath;
}

void StorageHandler::setDefaultFilePath(const std::string& filePath) {
    defaultFilePath = StringUtils::trim(filePath);
}

Word* StorageHandler::parseLineToWord(const std::string& line) const {
    std::string trimmed = StringUtils::trim(line);
    if (trimmed.empty() || trimmed[0] == '#') {
        return nullptr;
    }

    std::vector<std::string> fields = StringUtils::splitKeepEmpty(trimmed, '|');
    if (fields.size() < 10) {
        return nullptr;
    }

    std::string typeCode = StringUtils::toLower(fields[0]);
    const std::string& eng = fields[1];
    const std::string& vie = fields[2];
    const std::string& pron = fields[3];
    const std::string& example = fields[4];
    std::vector<std::string> syns = StringUtils::split(fields[5], ';');

    int box = 1;
    int correct = 0;
    int attempts = 0;
    try {
        box = std::stoi(fields[6]);
        correct = std::stoi(fields[7]);
        attempts = std::stoi(fields[8]);
    } catch (...) {
        box = 1;
        correct = 0;
        attempts = 0;
    }

    const std::string& extra1 = fields[9];
    std::string extra2 = (fields.size() > 10) ? fields[10] : "";
    std::string exampleVi = (fields.size() > 11) ? fields[11] : "";

    Word* word = nullptr;
    if (typeCode == "general") {
        word = new GeneralWord(eng, vie, pron, example, extra1, extra2, syns, box, correct, attempts);
    } else if (typeCode == "technical") {
        word = new TechnicalTerm(eng, vie, pron, example, extra1, extra2, syns, box, correct, attempts);
    } else if (typeCode == "idiom") {
        std::string context = extra2.empty() ? "Daily Conversation" : extra2;
        word = new Idiom(eng, vie, pron, example, extra1, context, syns, box, correct, attempts);
    } else {
        return nullptr;
    }

    if (word != nullptr) {
        word->setExampleTranslation(exampleVi);
        word->setSource(WordSource::LocalDatabase);
    }
    return word;
}

bool StorageHandler::saveToFile(const DictionaryManager& manager, const std::string& customPath) const {
    std::string targetPath = customPath.empty() ? defaultFilePath : customPath;
    if (targetPath.empty()) {
        return false;
    }

    FileUtils::ensureParentDirectory(targetPath);
    std::string tempPath = targetPath + ".tmp";

    std::ofstream out(FileUtils::toPath(tempPath), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    out << "# Interactive Multi-Language Vocabulary System - Local Vocabulary Database\n";
    out << "# Encoding: UTF-8\n";
    out << "# Lines starting with '#' are comments\n";
    out << "# Optional 12th column: ExampleVi\n";
    out << "# Source: LocalDatabase (non-Gemini words only)\n";
    out << "# Format: TYPE|English|Vietnamese|Pronunciation|Example|Synonyms(;)|LeitnerBox|Correct|Attempts|Extra1|Extra2|ExampleVi\n";

    for (const Word* w : manager.getAllWords()) {
        if (w != nullptr && !w->isFromGemini()) {
            out << w->serialize() << "\n";
        }
    }

    out.flush();
    if (!out.good()) {
        out.close();
        std::error_code ec;
        std::filesystem::remove(FileUtils::toPath(tempPath), ec);
        return false;
    }
    out.close();

    return FileUtils::replaceFile(tempPath, targetPath);
}

int StorageHandler::loadFromFile(DictionaryManager& manager, const std::string& customPath, bool clearExisting) const {
    std::string targetPath = customPath.empty() ? defaultFilePath : customPath;
    if (targetPath.empty()) {
        return -1;
    }

    std::ifstream in(FileUtils::toPath(targetPath), std::ios::binary);
    if (!in.is_open()) {
        return -1;
    }

    if (clearExisting) {
        manager.clearAll();
    }

    int loadedCount = 0;
    std::string line;
    while (std::getline(in, line)) {
        Word* word = parseLineToWord(line);
        if (word != nullptr) {
            if (manager.addWord(word)) {
                ++loadedCount;
            }
        }
    }

    return loadedCount;
}

std::string StorageHandler::csvEscape(const std::string& field) {
std::string escaped = StringUtils::replaceAll(field, "\"", "\"\"");
    return "\"" + escaped + "\"";
}

bool StorageHandler::exportToCSV(const DictionaryManager& manager, const std::string& csvPath) const {
if (csvPath.empty()) {
        return false;
    }

    FileUtils::ensureParentDirectory(csvPath);

    std::ofstream csvFile(FileUtils::toPath(csvPath), std::ios::binary | std::ios::trunc);
    if (!csvFile.is_open()) {
        return false;
    }

    csvFile << "\xEF\xBB\xBF";
    csvFile << "Category,Category (VI),English,Vietnamese,Pronunciation,LeitnerBox,AccuracyPct,Correct,Attempts,Synonyms,Example,Example (VI),Source\r\n";

    for (const Word* w : manager.getAllWords()) {
        if (w == nullptr) {
            continue;
        }

        std::string synJoined;
        const auto& syns = w->getSynonyms();
        for (std::size_t i = 0; i < syns.size(); ++i) {
            if (i > 0) {
                synJoined += "; ";
            }
            synJoined += syns[i];
        }

        std::ostringstream accStream;
        accStream << std::fixed << std::setprecision(1) << w->getAccuracyRate();

        std::string sourceLabel = w->isFromGemini() ? "Gemini AI" : "Local";
csvFile << csvEscape(w->getCategory()) << ","
        << csvEscape(w->getCategoryVi()) << ","
        << csvEscape(w->getEnglish()) << ","
        << csvEscape(w->getVietnamese()) << ","
        << csvEscape(w->getPronunciation()) << ","
        << w->getLeitnerBox() << ","
        << accStream.str() << ","
        << w->getCorrectCount() << ","
        << w->getAttemptCount() << ","
        << csvEscape(synJoined) << ","
        << csvEscape(w->getExampleSentence()) << ","
        << csvEscape(w->getExampleTranslation()) << ","
        << csvEscape(sourceLabel) << "\r\n";
    }

    csvFile.flush();
    csvFile.close();
    return !csvFile.fail();
}

bool StorageHandler::backupDatabase(std::string& backupPath) const {

    if (!FileUtils::exists(defaultFilePath)) {
        backupPath.clear();
        return false;
    }

    backupPath = "data/backups/vocabulary_db-" + FileUtils::currentLocalStamp() + ".txt";
    return FileUtils::copyFile(defaultFilePath, backupPath);
}

void StorageHandler::seedSampleVocabulary(DictionaryManager& manager) const {
    for (const std::string& line : SampleVocabulary::lines()) {
        Word* word = parseLineToWord(line);
        if (word != nullptr) {
            manager.addWord(word);
        }
    }
}

