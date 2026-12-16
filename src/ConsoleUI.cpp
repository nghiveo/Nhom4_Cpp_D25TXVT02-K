#include "../include/ConsoleUI.h"
#include "../include/StringUtils.h"
#include "../include/MenuRenderer.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

namespace {

void printFittedRow(const std::string& stt, const std::string& english, const std::string& type,
                    const std::string& box, const std::string& meaning) {
    const std::string row = StringUtils::fitWidth(stt, 4) +
                            StringUtils::fitWidth(english, 20) +
                            StringUtils::fitWidth(type, 10) +
                            StringUtils::fitWidth(box, 4) +
                            StringUtils::fitWidth(meaning, 36);
    std::cout << "  | " << row << " |\n";
}

std::vector<Word*> mergeUnique(const std::vector<Word*>& first, const std::vector<Word*>& second) {
    std::vector<Word*> merged;
    auto append = [&merged](const std::vector<Word*>& part) {
        for (Word* word : part) {
            if (word != nullptr &&
                std::find(merged.begin(), merged.end(), word) == merged.end()) {
                merged.push_back(word);
            }
        }
    };
    append(first);
    append(second);
    return merged;
}

} // namespace

ConsoleUI::ConsoleUI()
    : storage("data/vocabulary_db.txt"),
      geminiUI(dictionary, "data/gemini_config.json", "data/gemini_words.json"),
      isRunning(true) {}

ConsoleUI::~ConsoleUI() {}

bool ConsoleUI::saveAllData() {
    const bool textOk = storage.saveToFile(dictionary);
    if (!textOk) {
        std::cout << "  [!] Lỗi khi ghi file / Error writing '"
                  << storage.getDefaultFilePath() << "'.\n";
    }
    const bool jsonOk = geminiUI.saveWords();
    return textOk && jsonOk;
}

void ConsoleUI::initializeSystem() {
    std::cout << "  [*] Đang tải kho từ vựng...\n";
    const int loaded = storage.loadFromFile(dictionary, "", true);
    if (loaded <= 0) {
        storage.seedSampleVocabulary(dictionary);
        storage.saveToFile(dictionary);
        std::cout << "  [i] Đã tạo " << StringUtils::formatThousands(dictionary.getTotalWordCount())
                  << " từ mẫu.\n";
    } else {
        std::cout << "  [v] Đã tải " << StringUtils::formatThousands(static_cast<size_t>(loaded))
                  << " từ vựng\n";
    }
    geminiUI.initialize();
}

void ConsoleUI::printBanner() const {
    MenuRenderer::printTitle("HỆ THỐNG HỌC TỪ VỰNG ANH - VIỆT TƯƠNG TÁC (TOPIC 3)");
    std::cout << "  Tổng số từ: " << StringUtils::formatThousands(dictionary.getTotalWordCount())
              << " | Từ Gemini AI: " << dictionary.countBySource(WordSource::GeminiAI) << "\n";
    std::cout << "  " << geminiUI.statusText() << "\n";
    MenuRenderer::printBorder('-');
    MenuRenderer::printItem("1", "Tra cứu từ điển song ngữ");
    MenuRenderer::printItem("2", "Quản lý từ vựng & phân loại");
    MenuRenderer::printItem("3", "Ôn tập Leitner (Flashcard)");
    MenuRenderer::printItem("4", "Kiểm tra trắc nghiệm & gõ từ");
    MenuRenderer::printItem("5", "Thống kê tiến độ học tập");
    MenuRenderer::printItem("6", "Lưu / Nhập / Xuất dữ liệu");
    MenuRenderer::printItem("7", "Cài đặt Gemini AI");
    MenuRenderer::printItem("0", "Lưu dữ liệu & thoát");
    MenuRenderer::printBorder('=');
}

void ConsoleUI::runMainLoop() {
    initializeSystem();
    while (isRunning && std::cin.good()) {
        StringUtils::clearScreen();
        printBanner();
        const int choice = ConsoleInput::promptInt(MenuRenderer::choicePrompt(0, 7), 0, 7);
        if (!std::cin.good()) {
            break;
        }
        StringUtils::clearScreen();
        switch (choice) {
            case 1: handleLookupMenu(); break;
            case 2: handleWordManagementMenu(); break;
            case 3: handleLeitnerStudyMenu(); break;
            case 4: handleQuizMenu(); break;
            case 5: handleAnalyticsMenu(); break;
            case 6: handlePersistenceMenu(); break;
            case 7: geminiUI.showSettingsMenu(); break;
            case 0:
                saveAllData();
                std::cout << "  [v] Đã tự động lưu dữ liệu ('" << storage.getDefaultFilePath()
                          << "', '" << geminiUI.getWordsFilePath() << "').\n";
                std::cout << "  Tạm biệt! / Goodbye!\n";
                isRunning = false;
                break;
            default:
                break;
        }
    }
}

void ConsoleUI::handleLookupMenu() {
    while (std::cin.good()) {
        StringUtils::clearScreen();
        MenuRenderer::printTitle("TRA CỨU TỪ ĐIỂN SONG NGỮ", '-');
        MenuRenderer::printItem("1", "Tra Anh -> Việt (chính xác)");
        MenuRenderer::printItem("2", "Tra Việt -> Anh (chính xác)");
        MenuRenderer::printItem("3", "Tìm kiếm mở rộng Anh <-> Việt");
        MenuRenderer::printItem("4", "Tra theo từ đồng nghĩa");
        MenuRenderer::printItem("5", "Lịch sử tra cứu gần đây");
        MenuRenderer::printItem("6", "Các từ đã tra qua Gemini AI");
        MenuRenderer::printItem("0", "Quay lại menu chính");
        MenuRenderer::printTextLine("(*) Không có trong kho dữ liệu -> tra qua Gemini AI, lưu vào JSON.");
        const int choice = ConsoleInput::promptInt(MenuRenderer::choicePrompt(0, 6), 0, 6);
        if (!std::cin.good() || choice == 0) {
            return;
        }
        StringUtils::clearScreen();
        switch (choice) {
            case 1: handleExactLookup(LookupDirection::EnglishToVietnamese); break;
            case 2: handleExactLookup(LookupDirection::VietnameseToEnglish); break;
            case 3: handleKeywordSearch(); break;
            case 4: handleSynonymLookup(); break;
            case 5: handleLookupHistory(); break;
            case 6: geminiUI.showSavedWordsMenu(); break;
            default: break;
        }
    }
}

void ConsoleUI::showSuggestions(const std::vector<Word*>& suggestions) const {
    const size_t shown = std::min<size_t>(suggestions.size(), 8);
    for (size_t i = 0; i < shown; ++i) {
        const Word* word = suggestions[i];
        if (word == nullptr) {
            continue;
        }
        const std::string line = "     " + std::to_string(i + 1) + ". " +
                                 word->getEnglish() + " - " + word->getVietnamese();
        std::cout << StringUtils::truncateToWidth(line, 72) << "\n";
    }
    if (suggestions.size() > 8) {
        std::cout << "     ... (+" << (suggestions.size() - 8)
                  << " kết quả khác / more results)\n";
    }
}

void ConsoleUI::handleExactLookup(LookupDirection direction) {
    const bool englishToVietnamese = direction == LookupDirection::EnglishToVietnamese;
    const std::string prompt = englishToVietnamese
        ? "  >> Nhập từ tiếng Anh / Enter an English word: "
        : "  >> Nhập nghĩa tiếng Việt / Enter a Vietnamese meaning: ";
    const std::string query = ConsoleInput::promptNonEmptyString(prompt);
    if (query.empty()) {
        return;
    }

    Word* found = englishToVietnamese ? dictionary.lookupEnglishExact(query)
                                      : dictionary.lookupVietnameseExact(query);
    if (found != nullptr) {
        std::cout << "  [v] Tìm thấy trong kho dữ liệu\n";
        found->displayDetailed();
        ConsoleInput::waitForEnter();
        return;
    }

    std::cout << "  [!] Không tìm thấy mục chính xác cho \"" << query << "\".\n";
    const std::vector<Word*> suggestions = englishToVietnamese
        ? dictionary.searchEnglish(query)
        : dictionary.searchVietnamese(query);
    const bool hasSuggestions = !suggestions.empty();
    if (hasSuggestions) {
        showSuggestions(suggestions);
        std::cout << "  [i] Dùng mục [3] để tìm kiếm mở rộng / Use item [3] for a broader search.\n";
    }
    geminiUI.lookupWithFallback(query, direction, hasSuggestions);
    ConsoleInput::waitForEnter();
}

void ConsoleUI::handleKeywordSearch() {
    const std::string keyword = ConsoleInput::promptNonEmptyString(
        "  >> Nhập từ khóa bất kỳ / Enter any keyword: ");
    if (keyword.empty()) {
        return;
    }

    const std::vector<Word*> matches = mergeUnique(dictionary.searchEnglish(keyword),
                                                   dictionary.searchVietnamese(keyword));
    if (matches.empty()) {
        std::cout << "  [!] Không tìm thấy kết quả cho \"" << keyword << "\".\n";
        geminiUI.lookupWithFallback(keyword, LookupDirection::AutoDetect, false);
    } else {
        std::cout << "  [v] Tìm thấy " << matches.size() << " kết quả\n";
        for (Word* word : matches) {
            word->displayDetailed();
        }
    }
    ConsoleInput::waitForEnter();
}

void ConsoleUI::handleSynonymLookup() const {
    const std::string synonym = ConsoleInput::promptNonEmptyString(
        "  >> Nhập từ đồng nghĩa / Enter a synonym: ");
    if (synonym.empty()) {
        return;
    }
    const std::vector<Word*> matches = dictionary.searchBySynonym(synonym);
    if (matches.empty()) {
        std::cout << "  [!] Chưa có từ nào được ánh xạ với \"" << synonym << "\".\n";
    } else {
        for (Word* word : matches) {
            if (word != nullptr) {
                word->displayDetailed();
            }
        }
    }
    ConsoleInput::waitForEnter();
}

void ConsoleUI::handleLookupHistory() const {
    MenuRenderer::printTitle("LỊCH SỬ TRA CỨU", '-');
    const std::vector<std::string> history = dictionary.getRecentLookupHistory(15);
    if (history.empty()) {
        std::cout << "  (Chưa có lịch sử tra cứu trong phiên này)\n";
    } else {
        for (size_t i = 0; i < history.size(); ++i) {
            std::cout << "  " << std::setw(2) << (i + 1) << ". " << history[i] << "\n";
        }
    }
    ConsoleInput::waitForEnter();
}

void ConsoleUI::handleWordManagementMenu() {
    while (std::cin.good()) {
        StringUtils::clearScreen();
        MenuRenderer::printTitle("QUẢN LÝ TỪ VỰNG & PHÂN LOẠI", '-');
        MenuRenderer::printItem("1", "Xem danh sách (tất cả / theo loại / theo hộp)");
        MenuRenderer::printItem("2", "Thêm từ vựng mới");
        MenuRenderer::printItem("3", "Chỉnh sửa từ vựng");
        MenuRenderer::printItem("4", "Liên kết từ đồng nghĩa 2 chiều");
        MenuRenderer::printItem("5", "Xóa từ vựng");
        MenuRenderer::printItem("0", "Quay lại");
        const int choice = ConsoleInput::promptInt(MenuRenderer::choicePrompt(0, 5), 0, 5);
        if (!std::cin.good() || choice == 0) {
            return;
        }
        StringUtils::clearScreen();
        switch (choice) {
            case 1: handleListWordsFlow(); break;
            case 2: handleAddWordFlow(); break;
            case 3: handleEditWordFlow(); break;
            case 4: handleLinkSynonymsFlow(); break;
            case 5: handleDeleteWordFlow(); break;
            default: break;
        }
    }
}

void ConsoleUI::handleListWordsFlow() const {
    MenuRenderer::printTitle("LỌC DANH SÁCH TỪ VỰNG", '-');
    MenuRenderer::printItem("1", "Tất cả");
    MenuRenderer::printItem("2", "GENERAL - Từ thông dụng");
    MenuRenderer::printItem("3", "TECHNICAL - Thuật ngữ chuyên ngành");
    MenuRenderer::printItem("4", "IDIOM - Thành ngữ");
    MenuRenderer::printItem("5", "Theo hộp Leitner");
    MenuRenderer::printItem("6", "Từ Gemini AI");
    const int filter = ConsoleInput::promptInt(MenuRenderer::choicePrompt(1, 6), 1, 6);
    if (!std::cin.good()) {
        return;
    }

    std::vector<Word*> words;
    if (filter == 1) {
        const std::vector<Word*>& all = dictionary.getAllWords();
        words.assign(all.begin(), all.end());
    } else if (filter == 2) {
        words = dictionary.getWordsByCategory("GENERAL");
    } else if (filter == 3) {
        words = dictionary.getWordsByCategory("TECHNICAL");
    } else if (filter == 4) {
        words = dictionary.getWordsByCategory("IDIOM");
    } else if (filter == 5) {
        const int box = ConsoleInput::promptInt("  >> Nhập hộp Leitner (1-5): ", 1, 5);
        if (!std::cin.good()) {
            return;
        }
        words = dictionary.getWordsByLeitnerBox(box);
    } else {
        words = dictionary.getWordsBySource(WordSource::GeminiAI);
    }
    words.erase(std::remove(words.begin(), words.end(), nullptr), words.end());

    if (words.empty()) {
        std::cout << "  Không có từ vựng nào thỏa mãn điều kiện lọc\n";
        ConsoleInput::waitForEnter();
        return;
    }

    MenuRenderer::printBorder('-');
    printFittedRow("STT", "English", "Loại/Type", "Hộp", "Nghĩa tiếng Việt");
    MenuRenderer::printBorder('-');
    const size_t shown = std::min<size_t>(words.size(), 50);
    for (size_t i = 0; i < shown; ++i) {
        const Word* word = words[i];
        printFittedRow(std::to_string(i + 1),
                       word->getEnglish(),
                       word->getCategoryCode(),
                       "B" + std::to_string(word->getLeitnerBox()),
                       word->getVietnamese() + " " + word->getSpecificSummary());
    }
    MenuRenderer::printBorder('-');
    if (words.size() > 50) {
        std::cout << "  [i] Đang hiển thị 50 / " << words.size() << " mục đầu tiên...\n";
    }
    ConsoleInput::waitForEnter();
}

void ConsoleUI::handleAddWordFlow() {
    MenuRenderer::printTitle("THÊM TỪ VỰNG MỚI", '-');
    MenuRenderer::printItem("1", "Từ thông dụng / General Word");
    MenuRenderer::printItem("2", "Thuật ngữ chuyên ngành / Technical Term");
    MenuRenderer::printItem("3", "Thành ngữ - Cụm từ / Idiom");
    const int kind = ConsoleInput::promptInt(MenuRenderer::choicePrompt(1, 3), 1, 3);
    if (!std::cin.good()) {
        return;
    }

    const std::string eng = ConsoleInput::promptNonEmptyString("  >> Tiếng Anh / English: ");
    if (eng.empty()) {
        return;
    }
    if (dictionary.findExactEnglish(eng) != nullptr) {
        std::cout << "  [!] Từ \"" << eng << "\" đã tồn tại / Word already exists.\n";
        ConsoleInput::waitForEnter();
        return;
    }

    const std::string vie = ConsoleInput::promptNonEmptyString("  >> Nghĩa tiếng Việt / Vietnamese: ");
    if (vie.empty()) {
        return;
    }
    std::string pron = ConsoleInput::promptOptionalString("  >> Phiên âm / Pronunciation (Enter = /.../): ");
    if (pron.empty()) {
        pron = "/.../";
    }
    const std::string example = ConsoleInput::promptNonEmptyString("  >> Câu ví dụ / Example: ");
    if (example.empty()) {
        return;
    }
    const std::string exampleVi = ConsoleInput::promptOptionalString(
        "  >> Dịch câu ví dụ / Example translation: ");
    const std::string synLine = ConsoleInput::promptOptionalString(
        "  >> Từ đồng nghĩa, cách nhau bởi dấu phẩy / Synonyms: ");
    const std::vector<std::string> syns = StringUtils::split(synLine, ',');

    Word* word = nullptr;
    if (kind == 1) {
        const std::string pos = ConsoleInput::promptNonEmptyString("  >> Từ loại / Part of speech: ");
        if (pos.empty()) {
            return;
        }
        const std::string antonym = ConsoleInput::promptOptionalString("  >> Trái nghĩa / Antonym: ");
        word = new GeneralWord(eng, vie, pron, example, pos, antonym, syns, 1, 0, 0);
    } else if (kind == 2) {
        const std::string domain = ConsoleInput::promptNonEmptyString("  >> Lĩnh vực / Domain: ");
        if (domain.empty()) {
            return;
        }
        const std::string acronym = ConsoleInput::promptOptionalString("  >> Viết tắt / Acronym: ");
        word = new TechnicalTerm(eng, vie, pron, example, domain, acronym, syns, 1, 0, 0);
    } else {
        const std::string literal = ConsoleInput::promptNonEmptyString("  >> Nghĩa đen / Literal meaning: ");
        if (literal.empty()) {
            return;
        }
        std::string context = ConsoleInput::promptOptionalString(
            "  >> Ngữ cảnh / Context (Enter = Daily Conversation): ");
        if (context.empty()) {
            context = "Daily Conversation";
        }
        word = new Idiom(eng, vie, pron, example, literal, context, syns, 1, 0, 0);
    }

    word->setExampleTranslation(exampleVi);
    if (!dictionary.addWord(word)) {
        std::cout << "  [!] Không thể thêm từ / Failed to add word.\n";
        ConsoleInput::waitForEnter();
        return;
    }
    saveAllData();
    std::cout << "  [v] Đã thêm từ mới / Word added.\n";
    Word* stored = dictionary.findExactEnglish(eng);
    if (stored != nullptr) {
        stored->displayDetailed();
    }
    ConsoleInput::waitForEnter();
}

void ConsoleUI::handleEditWordFlow() {
    const std::string eng = ConsoleInput::promptNonEmptyString(
        "  >> Nhập từ tiếng Anh cần sửa / English word to edit: ");
    if (eng.empty()) {
        return;
    }
    Word* word = dictionary.findExactEnglish(eng);
    if (word == nullptr) {
        std::cout << "  [!] Không tìm thấy từ \"" << eng << "\".\n";
        ConsoleInput::waitForEnter();
        return;
    }
    word->displayDetailed();

    bool refresh = false;
    const std::string vie = ConsoleInput::promptOptionalString(
        "  >> Nghĩa tiếng Việt mới (Enter = giữ nguyên): ");
    if (!vie.empty()) {
        word->setVietnamese(vie);
        refresh = true;
    }
    const std::string pron = ConsoleInput::promptOptionalString(
        "  >> Phiên âm mới (Enter = giữ nguyên): ");
    if (!pron.empty()) {
        word->setPronunciation(pron);
    }
    const std::string example = ConsoleInput::promptOptionalString(
        "  >> Câu ví dụ mới (Enter = giữ nguyên): ");
    if (!example.empty()) {
        word->setExampleSentence(example);
    }
    const std::string exampleVi = ConsoleInput::promptOptionalString(
        "  >> Dịch câu ví dụ mới (Enter = giữ nguyên): ");
    if (!exampleVi.empty()) {
        word->setExampleTranslation(exampleVi);
    }
    const std::string synonym = ConsoleInput::promptOptionalString(
        "  >> Thêm một từ đồng nghĩa (Enter = bỏ qua): ");
    if (!synonym.empty()) {
        word->addSynonym(synonym);
        refresh = true;
    }
    if (refresh) {
        dictionary.refreshIndices();
    }
    saveAllData();
    std::cout << "  [v] Đã cập nhật thành công\n";
    word->displayDetailed();
    ConsoleInput::waitForEnter();
}

void ConsoleUI::handleLinkSynonymsFlow() {
    const std::string wordA = ConsoleInput::promptNonEmptyString("  >> Từ gốc A / Headword: ");
    if (wordA.empty()) {
        return;
    }
    const std::string wordB = ConsoleInput::promptNonEmptyString("  >> Từ đồng nghĩa B / Synonym: ");
    if (wordB.empty()) {
        return;
    }
    if (dictionary.linkSynonyms(wordA, wordB)) {
        saveAllData();
        std::cout << "  [v] Đã ánh xạ đồng nghĩa " << wordA << " <-> " << wordB << "\n";
    } else {
        std::cout << "  [!] Không tìm thấy từ gốc \"" << wordA << "\".\n";
    }
    ConsoleInput::waitForEnter();
}

void ConsoleUI::handleDeleteWordFlow() {
    const std::string eng = ConsoleInput::promptNonEmptyString(
        "  >> Nhập từ tiếng Anh cần xóa / English word to delete: ");
    if (eng.empty()) {
        return;
    }
    Word* word = dictionary.findExactEnglish(eng);
    if (word == nullptr) {
        std::cout << "  [!] Không tìm thấy từ \"" << eng << "\".\n";
        ConsoleInput::waitForEnter();
        return;
    }
    word->displayDetailed();
    if (!ConsoleInput::promptYesNo("  >> Xóa vĩnh viễn từ này? (y/n): ")) {
        std::cout << "  [i] Đã hủy\n";
        ConsoleInput::waitForEnter();
        return;
    }
    if (dictionary.removeWordByEnglish(eng)) {
        saveAllData();
        std::cout << "  [v] Đã xóa \"" << eng << "\".\n";
    } else {
        std::cout << "  [!] Không thể xóa từ \"" << eng << "\".\n";
    }
    ConsoleInput::waitForEnter();
}

void ConsoleUI::handleLeitnerStudyMenu() {
    while (std::cin.good()) {
        StringUtils::clearScreen();
        AnalyticsDashboard dashboard(dictionary);
        dashboard.renderLeitnerBoxOverview();
        MenuRenderer::printItem("1", "Ôn thông minh (ưu tiên hộp 1 -> 5)");
        MenuRenderer::printItem("2", "Ôn 1 hộp cụ thể");
        MenuRenderer::printItem("0", "Quay lại");
        const int mode = ConsoleInput::promptInt(MenuRenderer::choicePrompt(0, 2), 0, 2);
        if (!std::cin.good() || mode == 0) {
            return;
        }

        int targetBox = 0;
        if (mode == 2) {
            targetBox = ConsoleInput::promptInt("  >> Chọn hộp Leitner (1-5): ", 1, 5);
            if (!std::cin.good()) {
                return;
            }
        }
        const int count = ConsoleInput::promptInt("  >> Số thẻ (1-50): ", 1, 50);
        if (!std::cin.good()) {
            return;
        }

        QuizSession session(dictionary);
        session.runFlashcardSelfAssessment(static_cast<size_t>(count), targetBox);
        saveAllData();
        ConsoleInput::waitForEnter();
    }
}

void ConsoleUI::handleQuizMenu() {
    while (std::cin.good()) {
        StringUtils::clearScreen();
        MenuRenderer::printTitle("KIỂM TRA TỰ ĐỘNG CHẤM ĐIỂM", '-');
        MenuRenderer::printItem("1", "Trắc nghiệm Anh -> Việt");
        MenuRenderer::printItem("2", "Trắc nghiệm Việt -> Anh");
        MenuRenderer::printItem("3", "Gõ từ Việt -> Anh");
        MenuRenderer::printItem("0", "Quay lại");
        const int mode = ConsoleInput::promptInt(MenuRenderer::choicePrompt(0, 3), 0, 3);
        if (!std::cin.good() || mode == 0) {
            return;
        }

        const size_t total = dictionary.getTotalWordCount();
        int maxQ = static_cast<int>(std::min(total, static_cast<size_t>(200)));
        if (maxQ < 1) {
            maxQ = 1;
        }
        const int count = ConsoleInput::promptInt(
            "  >> Số câu (1-" + std::to_string(maxQ) + "): ", 1, maxQ);
        if (!std::cin.good()) {
            return;
        }

        QuizSession session(dictionary);
        if (mode == 1) {
            session.runMultipleChoiceQuiz(static_cast<size_t>(count), true);
        } else if (mode == 2) {
            session.runMultipleChoiceQuiz(static_cast<size_t>(count), false);
        } else {
            session.runTypingQuiz(static_cast<size_t>(count));
        }
        saveAllData();
        ConsoleInput::waitForEnter();
    }
}

void ConsoleUI::handleAnalyticsMenu() const {
    AnalyticsDashboard dashboard(dictionary);
    dashboard.renderFullDashboard();
    ConsoleInput::waitForEnter();
}

void ConsoleUI::handlePersistenceMenu() {
    while (std::cin.good()) {
        StringUtils::clearScreen();
        MenuRenderer::printTitle("LƯU / NHẬP / XUẤT DỮ LIỆU", '-');
        MenuRenderer::printItem("1", "Lưu ngay");
        MenuRenderer::printItem("2", "Nhập thêm từ file TXT");
        MenuRenderer::printItem("3", "Xuất CSV");
        MenuRenderer::printItem("4", "Khôi phục 60 từ mẫu");
        MenuRenderer::printItem("0", "Quay lại");
        const int choice = ConsoleInput::promptInt(MenuRenderer::choicePrompt(0, 4), 0, 4);
        if (!std::cin.good() || choice == 0) {
            return;
        }

        if (choice == 1) {
            if (saveAllData()) {
                std::cout << "  [v] Đã lưu " << dictionary.getTotalWordCount() << " từ.\n";
                std::cout << "      TXT : " << storage.getDefaultFilePath() << "\n";
                std::cout << "      JSON: " << geminiUI.getWordsFilePath() << "\n";
            }
        } else if (choice == 2) {
            const std::string path = ConsoleInput::promptNonEmptyString("  >> Đường dẫn file TXT: ");
            if (path.empty()) {
                return;
            }
            const int added = storage.loadFromFile(dictionary, path, false);
            if (added >= 0) {
                saveAllData();
                std::cout << "  [v] Đã nhập thêm " << added << " từ\n";
            } else {
                std::cout << "  [!] Không thể mở file\n";
            }
        } else if (choice == 3) {
            std::string csvPath = ConsoleInput::promptOptionalString(
                "  >> Tên file CSV (Enter = data/vocabulary_export.csv): ");
            if (csvPath.empty()) {
                csvPath = "data/vocabulary_export.csv";
            }
            if (storage.exportToCSV(dictionary, csvPath)) {
                std::cout << "  [v] Đã xuất CSV / Exported '" << csvPath << "'.\n";
            } else {
                std::cout << "  [!] Không thể xuất CSV / Export failed.\n";
            }
        } else if (choice == 4) {
            std::cout << "  [!] Thao tác này thay toàn bộ kho cục bộ. Từ Gemini được giữ lại.\n";
            if (!ConsoleInput::promptYesNo("  >> Khôi phục 60 từ mẫu? (y/n): ")) {
                std::cout << "  [i] Đã hủy\n";
            } else {
                std::string backupPath;
                if (storage.backupDatabase(backupPath)) {
                    std::cout << "  [v] Đã sao lưu / Backup: " << backupPath << "\n";
                } else {
                    std::cout << "  [i] Không có file để sao lưu / Nothing to back up.\n";
                }
                geminiUI.saveWords();
                dictionary.clearAll();
                storage.seedSampleVocabulary(dictionary);
                geminiUI.reloadWords();
                saveAllData();
                std::cout << "  [v] Đã khôi phục dữ liệu mẫu. Số từ hiện có: "
                          << dictionary.getTotalWordCount() << "\n";
            }
        }
        ConsoleInput::waitForEnter();
    }
}
