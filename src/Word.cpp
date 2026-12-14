#include "../include/Word.h"
#include "../include/StringUtils.h"
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <iostream>

Word::Word(const std::string& eng,
           const std::string& vie,
           const std::string& pron,
           const std::string& example,
           const std::vector<std::string>& syns,
           int box,
           int correct,
           int attempts) 
           : english(StringUtils::trim(eng)),
            vietnamese(StringUtils::trim(vie)),
            pronunciation(StringUtils::trim(pron)),
            exampleSentence(StringUtils::trim(example)),
            exampleTranslation(""),
            synonyms(syns),
            leitnerBox(std::clamp(box, 1, 5)),
            correctCount(std::max(0, correct)),
            attemptCount(std::max(0, attempts)),
            source(WordSource::LocalDatabase) {
                if (correctCount > attemptCount) {
                    attemptCount = correctCount;
                }
            }

Word::~Word() {}

std::string Word::getEnglish() const { return english; }
std::string Word::getVietnamese() const { return vietnamese; }
std::string Word::getPronunciation() const { return pronunciation; }
std::string Word::getExampleSentence() const { return exampleSentence; }
std::string Word::getExampleTranslation() const { return exampleTranslation; }

const std::vector<std::string>& Word::getSynonyms() const {
    return synonyms;
}

int Word::getLeitnerBox() const { return leitnerBox; }
int Word::getCorrectCount() const { return correctCount; }
int Word::getAttemptCount() const { return attemptCount; }
WordSource Word::getSource() const { return source; }

bool Word::isFromGemini() const { return source == WordSource::GeminiAI; }

void Word::setEnglish(const std::string& eng) { english = StringUtils::trim(eng); }
void Word::setVietnamese(const std::string& vie) { vietnamese = StringUtils::trim(vie); }
void Word::setPronunciation(const std::string& pron) { pronunciation = StringUtils::trim(pron); }
void Word::setExampleSentence(const std::string& example) { exampleSentence = StringUtils::trim(example); }
void Word::setExampleTranslation(const std::string& translation) { exampleTranslation = StringUtils::trim(translation); }
void Word::setSynonyms(const std::vector<std::string>& syns) { synonyms = syns; }
void Word::setSource(WordSource newSource) { source = newSource; }

void Word::addSynonym(const std::string& syn) {
    const std::string trimmed = StringUtils::trim(syn);
    if (trimmed.empty()) {
        return;
    }

    const std::string lowerTrimmed = StringUtils::toLower(trimmed);
    for (const std::string& existing : synonyms) {
        if (StringUtils::toLower(existing) == lowerTrimmed) {
            return;
        }
    }
    synonyms.push_back(trimmed);
}

void Word::setLeitnerBox(int box) {
    leitnerBox = std::clamp(box, 1, 5);
}

void Word::setStudyStats(int box, int correct, int attempts) {
    leitnerBox = std::clamp(box, 1, 5);
    correctCount = std::max(0, correct);
    attemptCount = std::max(0, attempts);
    attemptCount = std::max(correctCount, attemptCount);
}

void Word::recordReviewResult(bool isCorrect) {
    ++attemptCount;
    if (isCorrect) {
        ++correctCount;
        if (leitnerBox < 5) {
            ++leitnerBox;
        }
    } else {
        leitnerBox = 1;
    }
}

double Word::getAccuracyRate() const {
    if (attemptCount == 0) {
        return 0.0;
    }
    return static_cast<double>(correctCount) / static_cast<double>(attemptCount) * 100.0;
}

bool Word::isWeakWord() const {
    if (attemptCount == 0) {
        return false;
    }
    return leitnerBox <= 2 || getAccuracyRate() < 60.0;
}

std::string Word::getMasteryLabel() const {
    switch (leitnerBox) {
        case 1:
            return "Hộp 1 - Mới (ôn mỗi ngày) / Box 1 - New (daily)";
        case 2:
            return "Hộp 2 - Sơ cấp (2 ngày) / Box 2 - Every 2 days";
        case 3:
            return "Hộp 3 - Trung cấp (4 ngày) / Box 3 - Every 4 days";
        case 4:
            return "Hộp 4 - Nâng cao (hằng tuần) / Box 4 - Weekly";
        case 5:
            return "Hộp 5 - Thành thạo / Box 5 - Mastered";
        default:
            return "Hộp 1 - Mới / Box 1 - New";
    }
}

std::string Word::getSourceLabel() const {
    if (source == WordSource::GeminiAI) {
        return "Gemini AI (lưu tại / saved in data/gemini_words.json)";
    }
    return "Kho dữ liệu cục bộ / Local database";
}

std::string Word::getCategoryBilingual() const {
    return getCategoryVi() + " / " + getCategory();
}

void Word::printDetailHeader(const std::string& categoryLabel) const {
    const std::string border = "  +" + std::string(76, '-') + "+";
    std::cout << border << '\n';

    std::string title = "[" + categoryLabel + "]  " + english;
    if (!pronunciation.empty()) {
        title += "  " + pronunciation;
    }

    for (const std::string& line : StringUtils::wrapText(title, 74)) {
        std::cout << "  | " << line << '\n';
    }
    std::cout << border << '\n';
}

void Word::printDetailField(const std::string& label, const std::string& value) {
    const std::string displayValue = value.empty() ? "N/A" : value;
    const std::vector<std::string> lines = StringUtils::wrapText(displayValue, DETAIL_VALUE_WIDTH);

    for (size_t i = 0; i < lines.size(); ++i) {
        std::cout << "  | ";
        if (i == 0) {
            std::cout << StringUtils::padRight(label, DETAIL_LABEL_WIDTH) << ": " << lines[i] << '\n';
        } else {
            std::cout << std::string(DETAIL_LABEL_WIDTH, ' ') << "  " << lines[i] << '\n';
        }
    }
}

void Word::printStudyFields() const {
    printDetailField("Ví dụ / Example", exampleSentence);
    if (!exampleTranslation.empty()) {
        printDetailField("Dịch ví dụ / Translation", exampleTranslation);
    }
    printDetailField("Hộp Leitner / Box", getMasteryLabel());

    std::ostringstream accuracy;
    accuracy << std::fixed << std::setprecision(1) << getAccuracyRate()
             << "% (" << correctCount << "/" << attemptCount
             << " lần đúng / correct)";
    printDetailField("Độ chính xác / Accuracy", accuracy.str());
    printDetailField("Nguồn / Source", getSourceLabel());
}

void Word::printDetailFooter() {
    std::cout << "  +" << std::string(76, '-') << "+\n";
}

std::string Word::serializeCommonFields(const std::string& typeCode) const {
    std::ostringstream out;
    out << StringUtils::sanitizeField(typeCode) << '|'
        << StringUtils::sanitizeField(english) << '|'
        << StringUtils::sanitizeField(vietnamese) << '|'
        << StringUtils::sanitizeField(pronunciation) << '|'
        << StringUtils::sanitizeField(exampleSentence) << '|'
        << StringUtils::sanitizeField(StringUtils::join(synonyms, ";")) << '|'
        << leitnerBox << '|'
        << correctCount << '|'
        << attemptCount;
    return out.str();
}

GeneralWord::GeneralWord(const std::string& eng,
                         const std::string& vie,
                         const std::string& pron,
                         const std::string& example,
                         const std::string& pos,
                         const std::string& ant,
                         const std::vector<std::string>& syns,
                         int box,
                         int correct,
                         int attempts)
    : Word(eng, vie, pron, example, syns, box, correct, attempts),
      partOfSpeech(StringUtils::trim(pos)),
      antonym(StringUtils::trim(ant)) {}

GeneralWord::~GeneralWord() {}

std::string GeneralWord::getPartOfSpeech() const { return partOfSpeech; }
std::string GeneralWord::getAntonym() const { return antonym; }
void GeneralWord::setPartOfSpeech(const std::string& pos) { partOfSpeech = StringUtils::trim(pos); }
void GeneralWord::setAntonym(const std::string& ant) { antonym = StringUtils::trim(ant); }

std::string GeneralWord::getCategory() const { return "General Word"; }
std::string GeneralWord::getCategoryVi() const { return "Từ thông dụng"; }
std::string GeneralWord::getCategoryCode() const { return "GENERAL"; }

std::string GeneralWord::getSpecificSummary() const {
    std::string summary = "[" + partOfSpeech + "]";
    if (!antonym.empty()) {
        summary += " Trái nghĩa/Ant.: " + antonym;
    }
    return summary;
}

std::string GeneralWord::getStudyHint() const {
    std::string hint = "Từ loại / POS: " + (partOfSpeech.empty() ? "N/A" : partOfSpeech);
    if (!antonym.empty()) {
        hint += " | Trái nghĩa / Opposite: " + antonym;
    }
    return hint;
}

void GeneralWord::displayDetailed() const {
    printDetailHeader(getCategoryBilingual());
    printDetailField("Nghĩa / Meaning", vietnamese);
    printDetailField("Từ loại / Part of speech", partOfSpeech);
    printDetailField("Trái nghĩa / Antonym", antonym);
    printDetailField("Đồng nghĩa / Synonyms", StringUtils::join(synonyms, ", "));
    printStudyFields();
    printDetailFooter();
}

std::string GeneralWord::serialize() const {
    return serializeCommonFields("GENERAL") + "|" 
        + StringUtils::sanitizeField(partOfSpeech) + "|"
        + StringUtils::sanitizeField(antonym) + "|"
        + StringUtils::sanitizeField(exampleTranslation);
}

TechnicalTerm::TechnicalTerm(const std::string& eng,
                             const std::string& vie,
                             const std::string& pron,
                             const std::string& example,
                             const std::string& domain,
                             const std::string& acro,
                             const std::vector<std::string>& syns,
                             int box,
                             int correct,
                             int attempts)
    : Word(eng, vie, pron, example, syns, box, correct, attempts),
      domainField(StringUtils::trim(domain)),
      acronym(StringUtils::trim(acro)) {}

TechnicalTerm::~TechnicalTerm() {}

std::string TechnicalTerm::getDomainField() const { return domainField; }
std::string TechnicalTerm::getAcronym() const { return acronym; }
void TechnicalTerm::setDomainField(const std::string& domain) { domainField = StringUtils::trim(domain); }
void TechnicalTerm::setAcronym(const std::string& acro) { acronym = StringUtils::trim(acro); }

std::string TechnicalTerm::getCategory() const { return "Technical Term"; }
std::string TechnicalTerm::getCategoryVi() const { return "Thuật ngữ chuyên ngành"; }
std::string TechnicalTerm::getCategoryCode() const { return "TECHNICAL"; }

std::string TechnicalTerm::getSpecificSummary() const {
    std::string summary = "[" + domainField + "]";
    if (!acronym.empty()) {
        summary += " Viết tắt/Acronym: " + acronym;
    }
    return summary;
}

std::string TechnicalTerm::getStudyHint() const {
    std::string hint = "Lĩnh vực / Domain: " + (domainField.empty() ? "N/A" : domainField);
    if (!acronym.empty()) {
        hint += " | Viết tắt / Acronym: " + acronym;
    }
    return hint;
}

void TechnicalTerm::displayDetailed() const {
    printDetailHeader(getCategoryBilingual());
    printDetailField("Nghĩa / Meaning", vietnamese);
    printDetailField("Lĩnh vực / Domain", domainField);
    printDetailField("Viết tắt / Acronym", acronym);
    printDetailField("Thuật ngữ gần / Related", StringUtils::join(synonyms, ", "));
    printStudyFields();
    printDetailFooter();
}

std::string TechnicalTerm::serialize() const {
    return serializeCommonFields("TECHNICAL") + "|"
        + StringUtils::sanitizeField(domainField) + "|"
        + StringUtils::sanitizeField(acronym) + "|"
        + StringUtils::sanitizeField(exampleTranslation);
}


Idiom::Idiom(const std::string& eng,
             const std::string& vie,
             const std::string& pron,
             const std::string& example,
             const std::string& literal,
             const std::string& context,
             const std::vector<std::string>& syns,
             int box,
             int correct,
             int attempts)
    : Word(eng, vie, pron, example, syns, box, correct, attempts),
      literalMeaning(StringUtils::trim(literal)),
      usageContext(StringUtils::trim(context)) {}

Idiom::~Idiom() {}

std::string Idiom::getLiteralMeaning() const { return literalMeaning; }
std::string Idiom::getUsageContext() const { return usageContext; }
void Idiom::setLiteralMeaning(const std::string& literal) { literalMeaning = StringUtils::trim(literal); }
void Idiom::setUsageContext(const std::string& context) { usageContext = StringUtils::trim(context); }

std::string Idiom::getCategory() const { return "Idiom / Phrase"; }
std::string Idiom::getCategoryVi() const { return "Thành ngữ - Cụm từ"; }
std::string Idiom::getCategoryCode() const { return "IDIOM"; }

std::string Idiom::getSpecificSummary() const {
    std::string summary = "[" + usageContext + "]";
    if (!literalMeaning.empty()) {
        summary += " Nghĩa đen/Literal: " + literalMeaning;
    }
    return summary;
}

std::string Idiom::getStudyHint() const {
    std::string hint = "Ngữ cảnh / Context: " + (usageContext.empty() ? "N/A" : usageContext);
    if (!literalMeaning.empty()) {
        hint += " | Nghĩa đen / Literal: " + literalMeaning;
    }
    return hint;
}

void Idiom::displayDetailed() const {
    printDetailHeader(getCategoryBilingual());
    printDetailField("Nghĩa / Meaning", vietnamese);
    printDetailField("Nghĩa đen / Literal", literalMeaning);
    printDetailField("Ngữ cảnh / Context", usageContext);
    printDetailField("Cách nói khác / Similar", StringUtils::join(synonyms, ", "));
    printStudyFields();
    printDetailFooter();
}

std::string Idiom::serialize() const {
    return serializeCommonFields("IDIOM") + "|"
        + StringUtils::sanitizeField(literalMeaning) + "|"
        + StringUtils::sanitizeField(usageContext) + "|"
        + StringUtils::sanitizeField(exampleTranslation);
}
