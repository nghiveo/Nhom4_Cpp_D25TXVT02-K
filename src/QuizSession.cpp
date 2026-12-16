/* ============================================================================
 * FILE   : src/QuizSession.cpp
 * MODULE : QuizSession - ôn tập Leitner (flashcard) và 2 dạng bài kiểm tra tự chấm điểm
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 4 - Tính năng "Học theo Leitner + Quiz tự chấm điểm + Dashboard"
 * ĐỀ BÀI  : Course Project - Topic 3, Business Requirement #4 (Leitner Box System,
 *           mastery level 1..5) và #5 (Interactive Self-Assessment & Auto-Graded Quiz)
 * ----------------------------------------------------------------------------
 * HỆ THỐNG LEITNER (Spaced Repetition - lặp lại ngắt quãng)
 *   Mỗi từ nằm trong 1 trong 5 "hộp" (box). Hộp 1 = mới/hay quên -> ôn nhiều nhất.
 *     - Trả lời ĐÚNG  -> lên 1 hộp (tối đa hộp 5 = thành thạo).
 *     - Trả lời SAI   -> quay về hộp 1.
 *   Luật này đã nằm trong Word::recordReviewResult(bool) (Thành viên 1). Ở đây CHỈ GỌI hàm đó,
 *   không tự sửa leitnerBox.
 *
 * 3 CHẾ ĐỘ HỌC
 *   1. runFlashcardSelfAssessment : lật thẻ, người học TỰ đánh giá "nhớ / quên".
 *   2. runMultipleChoiceQuiz      : trắc nghiệm 4 đáp án (Anh->Việt hoặc Việt->Anh), máy chấm.
 *   3. runTypingQuiz              : cho nghĩa Việt, gõ từ tiếng Anh, máy chấm (không phân biệt hoa thường).
 *
 * LỊCH SỬ TRẢ LỜI: std::stack<QuizAnswerRecord> answerHistory (LIFO -> câu mới nhất ở đỉnh).
 *
 * GIAO DIỆN: dùng MenuRenderer::printTitle / printTextLine / printBorder và StringUtils::clearScreen
 *   để thống nhất giao diện với ConsoleUI. Mọi thông báo nên song ngữ "Tiếng Việt / English".
 *
 * KIẾN THỨC C++17: std::mt19937 + std::uniform_int_distribution (<random>), std::shuffle,
 *   std::stable_sort + lambda comparator, std::stack, std::getline, tham chiếu thành viên
 *   (DictionaryManager& dictionary).
 *
 * TIÊU CHÍ HOÀN THÀNH
 *   [ ] Từ hộp thấp / độ chính xác thấp được hỏi trước.
 *   [ ] Nhập sai định dạng (vd "E", "abc") không làm chương trình lỗi, phải hỏi lại.
 *   [ ] Nhấn 'q' / '0' thoát giữa chừng vẫn hiện bảng tổng kết.
 *   [ ] Không bị chậm khi kho có 100.000+ từ (không sort toàn bộ kho).
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR trong include/QuizSession.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng chữ ký) rồi mới định nghĩa ở file này. Chữ ký constructor là
 *   "hợp đồng" với các thành viên khác - sai chữ ký thì code của họ không biên dịch được.
 *
 * GIT: nhánh  feature/study-quiz-analytics  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/QuizSession.h"
#include "../include/StringUtils.h"
#include "../include/MenuRenderer.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <random>
#include <chrono>
#include <sstream>

// ============================================================================
//  QuizAnswerRecord - lưu kết quả 1 câu trả lời (để in lịch sử cuối phiên)
// ============================================================================

QuizAnswerRecord::QuizAnswerRecord(Word* w, int prevB, int newB, bool correct, const std::string& resp)
    : wordPtr(w), previousBox(prevB), newBox(newB), wasCorrect(correct), userResponse(resp) {}

QuizAnswerRecord::~QuizAnswerRecord() {}

Word* QuizAnswerRecord::getWord() const { return wordPtr; }
int QuizAnswerRecord::getPreviousBox() const { return previousBox; }
int QuizAnswerRecord::getNewBox() const { return newBox; }
bool QuizAnswerRecord::isCorrect() const { return wasCorrect; }
std::string QuizAnswerRecord::getUserResponse() const { return userResponse; }

// ============================================================================
//  QuizSession
// ============================================================================

QuizSession::QuizSession(DictionaryManager& dict)
    : dictionary(dict), totalQuestions(0), correctAnswers(0) {}

QuizSession::~QuizSession() {}

int QuizSession::getTotalQuestions() const { return totalQuestions; }
int QuizSession::getCorrectAnswers() const { return correctAnswers; }

double QuizSession::getSessionScorePercentage() const {
    if (totalQuestions == 0) {
        return 0.0;
    }
    return static_cast<double>(correctAnswers) / static_cast<double>(totalQuestions) * 100.0;
}

std::string QuizSession::calculateLetterGrade(double percentage) const {
    if (percentage >= 90.0) {
        return "A+ (Xuất sắc / Master)";
    }
    if (percentage >= 80.0) {
        return "A  (Giỏi / Excellent)";
    }
    if (percentage >= 70.0) {
        return "B  (Khá / Good)";
    }
    if (percentage >= 50.0) {
        return "C  (Trung bình / Fair)";
    }
    return "D  (Cần ôn tập thêm / Needs review)";
}

std::vector<Word*> QuizSession::selectLeitnerPriorityWords(size_t count, int targetBox) const {
    if (count == 0) {
        return {};
    }

    std::vector<Word*> filteredPool;
    const std::vector<Word*>* poolPtr = nullptr;
    if (targetBox >= 1 && targetBox <= 5) {
        filteredPool = dictionary.getWordsByLeitnerBox(targetBox);
        poolPtr = &filteredPool;
    } else {
        poolPtr = &dictionary.getAllWords();
    }

    const std::vector<Word*>& pool = *poolPtr;
    if (pool.empty()) {
        return {};
    }

    const auto seed = static_cast<std::mt19937::result_type>(
        std::chrono::system_clock::now().time_since_epoch().count());
    std::mt19937 rng(seed);

    std::vector<Word*> candidates;
    std::vector<Word*> unstudied;
    for (Word* w : pool) {
        if (w == nullptr) {
            continue;
        }
        if (w->getAttemptCount() > 0 || w->getLeitnerBox() > 1) {
            candidates.push_back(w);
        } else {
            unstudied.push_back(w);
        }
    }

    std::shuffle(candidates.begin(), candidates.end(), rng);

    if (!unstudied.empty()) {
        const size_t minDesired = (count > unstudied.size() / 2)
            ? unstudied.size()
            : std::max(count * 2, static_cast<size_t>(100));
        const size_t sampleCount = std::min(unstudied.size(), minDesired);
        candidates.reserve(candidates.size() + sampleCount);

        for (size_t i = 0; i < sampleCount; ++i) {
            std::uniform_int_distribution<size_t> dist(i, unstudied.size() - 1);
            const size_t pick = dist(rng);
            std::swap(unstudied[i], unstudied[pick]);
            candidates.push_back(unstudied[i]);
        }
    }

    std::stable_sort(candidates.begin(), candidates.end(), [](const Word* a, const Word* b) {
        if (a->getLeitnerBox() != b->getLeitnerBox()) {
            return a->getLeitnerBox() < b->getLeitnerBox();
        }
        return a->getAccuracyRate() < b->getAccuracyRate();
    });

    if (candidates.size() > count) {
        candidates.resize(count);
    }
    return candidates;
}

void QuizSession::runFlashcardSelfAssessment(size_t cardCount, int filterBox) {
    std::vector<Word*> cards = selectLeitnerPriorityWords(cardCount, filterBox);
    if (cards.empty()) {
        std::cout << "\n  [!] Không có từ vựng nào trong hộp Leitner này để ôn tập / No words in this Leitner box.\n";
        return;
    }

    totalQuestions = 0;
    correctAnswers = 0;
    answerHistory = std::stack<QuizAnswerRecord>();

    for (size_t i = 0; i < cards.size(); ++i) {
        Word* current = cards[i];
        if (current == nullptr) {
            continue;
        }

        StringUtils::clearScreen();
        MenuRenderer::printTitle("ÔN TẬP LEITNER - FLASHCARD TỰ ĐÁNH GIÁ");

        std::string status = "Thẻ / Card " + std::to_string(i + 1) + "/" + std::to_string(cards.size()) +
                             " | Hộp hiện tại / Current box: " + std::to_string(current->getLeitnerBox()) + "/5";
        if (filterBox >= 1 && filterBox <= 5) {
            status += " | Lọc hộp / Filter box: " + std::to_string(filterBox);
        }
        MenuRenderer::printTextLine(status);
        MenuRenderer::printBorder('-');

        std::string wordDisplay = current->getEnglish();
        if (!current->getPronunciation().empty()) {
            wordDisplay += "  " + current->getPronunciation();
        }
        MenuRenderer::printTextLine("MẶT TRƯỚC / FRONT:");
        MenuRenderer::printTextLine("  Từ / Word    : " + wordDisplay);
        MenuRenderer::printTextLine("  Loại / Type  : " + current->getCategoryBilingual());
        MenuRenderer::printTextLine("  Gợi ý / Hint : " + current->getStudyHint());
        MenuRenderer::printBorder('=');

        std::cout << "  Nhấn [ENTER] để lật thẻ (hoặc gõ 'q' / '0' để kết thúc sớm) / Press [ENTER] to flip ('q'/'0' to quit): ";
        std::string flipInput;
        if (!std::getline(std::cin, flipInput)) {
            if (totalQuestions > 0) {
                displaySessionSummary();
            }
            return;
        }

        const std::string flipLower = StringUtils::toLower(flipInput);
        if (flipLower == "q" || flipLower == "0") {
            std::cout << "\n  [i] Kết thúc phiên ôn tập sớm / Ending study session early.\n";
            break;
        }

        std::cout << "\n";
        current->displayDetailed();

        const int prevBox = current->getLeitnerBox();
        const int nextIfRemembered = std::min(5, prevBox + 1);
        std::cout << "\n  Tự đánh giá mức độ ghi nhớ / Self-assessment:\n";
        std::cout << "    [1] Đã nhớ rõ / Remembered (Lên hộp / Up to box " << nextIfRemembered << ")\n";
        std::cout << "    [2] Chưa nhớ / Quên / Forgot (Về hộp 1 / Back to box 1)\n";
        std::cout << "    [0] Kết thúc phiên ôn tập / End session\n";

        while (true) {
            std::cout << "  >> Chọn đánh giá (1, 2 hoặc 0) / Choose (1, 2 or 0): ";
            std::string choice;
            if (!std::getline(std::cin, choice)) {
                if (totalQuestions > 0) {
                    displaySessionSummary();
                }
                return;
            }

            const std::string trimmed = StringUtils::toLower(choice);
            if (trimmed == "0" || trimmed == "q") {
                displaySessionSummary();
                return;
            }
            if (trimmed == "1" || trimmed == "2") {
                const bool remembered = (trimmed == "1");
                current->recordReviewResult(remembered);
                const int newBox = current->getLeitnerBox();

                ++totalQuestions;
                if (remembered) {
                    ++correctAnswers;
                    std::cout << "  [v] Tốt lắm! / Great! Hộp / Box: " << prevBox << " -> " << newBox << "\n";
                } else {
                    std::cout << "  [i] Cần ôn thêm / Keep practicing! Hộp / Box: " << prevBox << " -> " << newBox << "\n";
                }

                answerHistory.push(QuizAnswerRecord(
                    current, prevBox, newBox, remembered, remembered ? "Remembered" : "Forgot"));
                break;
            }

            std::cout << "  [!] Vui lòng nhập 1, 2 hoặc 0 / Please enter 1, 2 or 0.\n";
        }
    }

    displaySessionSummary();
}

void QuizSession::runMultipleChoiceQuiz(size_t questionCount, bool englishToVietnamese) {
    const std::vector<Word*>& allWords = dictionary.getAllWords();
    if (allWords.size() < 4) {
        std::cout << "\n  [!] Cần ít nhất 4 từ vựng để tạo câu hỏi 4 đáp án / Need at least 4 words for a 4-option quiz.\n";
        return;
    }

    std::vector<Word*> quizWords = selectLeitnerPriorityWords(questionCount, 0);
    if (quizWords.empty()) {
        std::cout << "\n  [!] Từ điển đang trống / Dictionary is empty.\n";
        return;
    }

    totalQuestions = 0;
    correctAnswers = 0;
    answerHistory = std::stack<QuizAnswerRecord>();

    const auto seed = static_cast<std::mt19937::result_type>(
        std::chrono::system_clock::now().time_since_epoch().count());
    std::mt19937 rng(seed);
    std::uniform_int_distribution<size_t> wordDist(0, allWords.size() - 1);

    for (size_t i = 0; i < quizWords.size(); ++i) {
        Word* target = quizWords[i];
        if (target == nullptr) {
            continue;
        }

        std::vector<Word*> options;
        options.reserve(4);
        options.push_back(target);

        int attempts = 0;
        while (options.size() < 4 && attempts < 100) {
            ++attempts;
            Word* candidate = allWords[wordDist(rng)];
            if (candidate == nullptr) {
                continue;
            }
            if (std::find(options.begin(), options.end(), candidate) != options.end()) {
                continue;
            }

            if (attempts < 50) {
                bool duplicateText = false;
                const std::string candText = englishToVietnamese
                    ? StringUtils::toLower(candidate->getVietnamese())
                    : StringUtils::toLower(candidate->getEnglish());
                for (const Word* existing : options) {
                    const std::string existText = englishToVietnamese
                        ? StringUtils::toLower(existing->getVietnamese())
                        : StringUtils::toLower(existing->getEnglish());
                    if (candText == existText) {
                        duplicateText = true;
                        break;
                    }
                }
                if (duplicateText) {
                    continue;
                }
            }

            options.push_back(candidate);
        }

        if (options.size() < 4) {
            for (Word* candidate : allWords) {
                if (options.size() >= 4) {
                    break;
                }
                if (candidate != nullptr &&
                    std::find(options.begin(), options.end(), candidate) == options.end()) {
                    options.push_back(candidate);
                }
            }
        }

        std::shuffle(options.begin(), options.end(), rng);

        size_t correctIndex = 0;
        for (size_t idx = 0; idx < options.size(); ++idx) {
            if (options[idx] == target) {
                correctIndex = idx;
                break;
            }
        }

        StringUtils::clearScreen();
        if (englishToVietnamese) {
            MenuRenderer::printTitle("TRẮC NGHIỆM ANH -> VIỆT / MULTIPLE CHOICE (EN -> VI)");
        } else {
            MenuRenderer::printTitle("TRẮC NGHIỆM VIỆT -> ANH / MULTIPLE CHOICE (VI -> EN)");
        }

        const std::string status = "Câu / Question " + std::to_string(i + 1) + "/" + std::to_string(quizWords.size()) +
                                   " | " + target->getCategoryBilingual() +
                                   " | Hộp / Box " + std::to_string(target->getLeitnerBox());
        MenuRenderer::printTextLine(status);
        MenuRenderer::printBorder('-');

        if (englishToVietnamese) {
            std::string promptWord = target->getEnglish();
            if (!target->getPronunciation().empty()) {
                promptWord += "  " + target->getPronunciation();
            }
            MenuRenderer::printTextLine("Chọn nghĩa tiếng Việt đúng cho từ / Choose the Vietnamese meaning:");
            MenuRenderer::printTextLine("  >> " + promptWord);
            MenuRenderer::printTextLine("  Gợi ý / Hint: " + target->getStudyHint());
            MenuRenderer::printBorder('-');

            for (size_t idx = 0; idx < options.size(); ++idx) {
                const char label = static_cast<char>('A' + idx);
                const std::string meaning = StringUtils::truncateToWidth(options[idx]->getVietnamese(), 68);
                MenuRenderer::printTextLine("[" + std::string(1, label) + "] " + meaning);
            }
        } else {
            MenuRenderer::printTextLine("Chọn từ tiếng Anh đúng cho nghĩa / Choose the English word for:");
            const std::vector<std::string> wrapped = StringUtils::wrapText(target->getVietnamese(), 70);
            for (const std::string& line : wrapped) {
                MenuRenderer::printTextLine("  " + line);
            }
            MenuRenderer::printTextLine("  Gợi ý / Hint: " + target->getStudyHint());
            MenuRenderer::printBorder('-');

            for (size_t idx = 0; idx < options.size(); ++idx) {
                const char label = static_cast<char>('A' + idx);
                std::string optText = options[idx]->getEnglish();
                if (!options[idx]->getPronunciation().empty()) {
                    optText += "  " + options[idx]->getPronunciation();
                }
                MenuRenderer::printTextLine("[" + std::string(1, label) + "] " + optText);
            }
        }
        MenuRenderer::printBorder('=');

        size_t chosenIndex = 0;
        while (true) {
            std::cout << "  >> Chọn đáp án (A-D) hoặc 'q'/'0' để thoát / Answer (A-D) or 'q'/'0' to quit: ";
            std::string rawAnswer;
            if (!std::getline(std::cin, rawAnswer)) {
                displaySessionSummary();
                return;
            }

            const std::string lower = StringUtils::toLower(rawAnswer);
            if (lower == "q" || lower == "0") {
                std::cout << "\n  [i] Dừng bài kiểm tra sớm / Stopping quiz early.\n";
                displaySessionSummary();
                return;
            }

            if (lower.size() == 1 && lower[0] >= 'a') {
                const size_t idx = static_cast<size_t>(lower[0] - 'a');
                if (idx < options.size()) {
                    chosenIndex = idx;
                    break;
                }
            }

            std::cout << "  [!] Nhập không hợp lệ. Vui lòng nhập A, B, C hoặc D (hoặc 'q' để thoát) / Invalid input.\n";
        }

        const char chosenLetter = static_cast<char>('A' + chosenIndex);
        const char correctLetter = static_cast<char>('A' + correctIndex);
        const bool isCorrect = (chosenIndex == correctIndex);

        const int prevBox = target->getLeitnerBox();
        target->recordReviewResult(isCorrect);
        const int newBox = target->getLeitnerBox();

        ++totalQuestions;
        if (isCorrect) {
            ++correctAnswers;
            std::cout << "\n  [CHÍNH XÁC! / CORRECT!] " << target->getEnglish()
                      << " = " << target->getVietnamese() << "\n";
        } else {
            std::cout << "\n  [SAI! / WRONG!] Đáp án đúng / Correct answer: [" << correctLetter << "] "
                      << (englishToVietnamese ? target->getVietnamese() : target->getEnglish()) << "\n";
        }
        std::cout << "  Hộp Leitner / Leitner box: " << prevBox << " -> " << newBox << "\n";

        if (!target->getExampleSentence().empty()) {
            std::cout << "  Ví dụ / Example: " << target->getExampleSentence() << "\n";
            if (!target->getExampleTranslation().empty()) {
                std::cout << "  Dịch / Trans.  : " << target->getExampleTranslation() << "\n";
            }
        }

        answerHistory.push(QuizAnswerRecord(
            target, prevBox, newBox, isCorrect, std::string(1, chosenLetter)));

        std::cout << "\n  Nhấn [ENTER] để tiếp tục / Press [ENTER] to continue...";
        std::string pauseLine;
        if (!std::getline(std::cin, pauseLine)) {
            break;
        }
    }

    displaySessionSummary();
}

void QuizSession::runTypingQuiz(size_t questionCount) {
    std::vector<Word*> quizWords = selectLeitnerPriorityWords(questionCount, 0);
    if (quizWords.empty()) {
        std::cout << "\n  [!] Từ điển đang trống / Dictionary is empty.\n";
        return;
    }

    totalQuestions = 0;
    correctAnswers = 0;
    answerHistory = std::stack<QuizAnswerRecord>();

    for (size_t i = 0; i < quizWords.size(); ++i) {
        Word* target = quizWords[i];
        if (target == nullptr) {
            continue;
        }

        StringUtils::clearScreen();
        MenuRenderer::printTitle("GÕ TỪ CHỦ ĐỘNG: NGHĨA VIỆT -> TỪ TIẾNG ANH");

        const std::string status = "Câu / Question " + std::to_string(i + 1) + "/" + std::to_string(quizWords.size()) +
                                   " | " + target->getCategoryBilingual() +
                                   " | Hộp / Box " + std::to_string(target->getLeitnerBox());
        MenuRenderer::printTextLine(status);
        MenuRenderer::printBorder('-');

        MenuRenderer::printTextLine("Nghĩa tiếng Việt / Vietnamese meaning:");
        const std::vector<std::string> wrapped = StringUtils::wrapText(target->getVietnamese(), 70);
        for (const std::string& line : wrapped) {
            MenuRenderer::printTextLine("  " + line);
        }

        const std::string english = target->getEnglish();
        const std::string firstChar = StringUtils::takeWidth(english, 1);
        const size_t wordLen = StringUtils::displayWidth(english);

        MenuRenderer::printTextLine("Gợi ý / Hint      : " + target->getStudyHint());
        MenuRenderer::printTextLine("Gợi ý từ / Letters: Bắt đầu bằng '" + firstChar +
                                    "' | Độ dài / Length: " + std::to_string(wordLen) + " ký tự");
        MenuRenderer::printBorder('=');

        std::string userAnswer;
        bool exitEarly = false;
        while (true) {
            std::cout << "  >> Gõ từ tiếng Anh (hoặc 'q'/'0' để kết thúc sớm) / Type English word ('q'/'0' to quit): ";
            std::string rawInput;
            if (!std::getline(std::cin, rawInput)) {
                exitEarly = true;
                break;
            }

            const std::string trimmed = StringUtils::trim(rawInput);
            if (trimmed.empty()) {
                std::cout << "  [!] Vui lòng nhập từ tiếng Anh (hoặc 'q' để thoát) / Please enter a word.\n";
                continue;
            }

            const std::string lower = StringUtils::toLower(trimmed);
            if (lower == "q" || lower == "0") {
                std::cout << "\n  [i] Kết thúc bài kiểm tra sớm / Ending typing quiz early.\n";
                exitEarly = true;
                break;
            }

            userAnswer = trimmed;
            break;
        }

        if (exitEarly) {
            break;
        }

        const bool isCorrect = (StringUtils::toLower(userAnswer) == StringUtils::toLower(english));
        const int prevBox = target->getLeitnerBox();
        target->recordReviewResult(isCorrect);
        const int newBox = target->getLeitnerBox();

        ++totalQuestions;
        if (isCorrect) {
            ++correctAnswers;
            std::cout << "\n  [CHÍNH XÁC! / CORRECT!] " << english;
            if (!target->getPronunciation().empty()) {
                std::cout << "  " << target->getPronunciation();
            }
            std::cout << "\n  Hộp / Box: " << prevBox << " -> " << newBox << "\n";
        } else {
            std::cout << "\n  [CHƯA ĐÚNG! / NOT QUITE!] Đáp án đúng / Correct answer: " << english;
            if (!target->getPronunciation().empty()) {
                std::cout << "  " << target->getPronunciation();
            }
            std::cout << "\n";
            if (!target->getExampleSentence().empty()) {
                std::cout << "  Ví dụ / Example: " << target->getExampleSentence() << "\n";
                if (!target->getExampleTranslation().empty()) {
                    std::cout << "  Dịch / Trans.  : " << target->getExampleTranslation() << "\n";
                }
            }
            std::cout << "  Hộp / Box: " << prevBox << " -> " << newBox << "\n";
        }

        answerHistory.push(QuizAnswerRecord(target, prevBox, newBox, isCorrect, userAnswer));

        std::cout << "\n  Nhấn [ENTER] để tiếp tục / Press [ENTER] to continue...";
        std::string pauseLine;
        if (!std::getline(std::cin, pauseLine)) {
            break;
        }
    }

    displaySessionSummary();
}

void QuizSession::displaySessionSummary() const {
    StringUtils::clearScreen();
    MenuRenderer::printTitle("KẾT QUẢ PHIÊN HỌC / KIỂM TRA");

    if (totalQuestions == 0) {
        MenuRenderer::printTextLine("Chưa có câu hỏi nào được hoàn thành / No questions completed.");
        MenuRenderer::printBorder('=');
        return;
    }

    const int wrongAnswers = totalQuestions - correctAnswers;
    const double percentage = getSessionScorePercentage();
    std::ostringstream pctStream;
    pctStream << std::fixed << std::setprecision(1) << percentage << "%";

    MenuRenderer::printTextLine("Tổng số câu / Total questions : " + std::to_string(totalQuestions));
    MenuRenderer::printTextLine("Số câu đúng / Correct answers : " + std::to_string(correctAnswers));
    MenuRenderer::printTextLine("Số câu sai  / Wrong answers   : " + std::to_string(wrongAnswers));
    MenuRenderer::printTextLine("Tỷ lệ chính xác / Accuracy    : " + pctStream.str());
    MenuRenderer::printTextLine("Xếp loại / Letter grade       : " + calculateLetterGrade(percentage));
    MenuRenderer::printBorder('-');
    MenuRenderer::printTextLine("LỊCH SỬ TRẢ LỜI (MỚI -> CŨ) / ANSWER HISTORY (NEWEST -> OLDEST):");

    std::stack<QuizAnswerRecord> historyCopy = answerHistory;
    int index = 1;
    while (!historyCopy.empty()) {
        const QuizAnswerRecord& rec = historyCopy.top();
        const std::string wordText = (rec.getWord() != nullptr) ? rec.getWord()->getEnglish() : "(unknown)";
        const std::string statusTag = rec.isCorrect() ? "[ĐÚNG / RIGHT]" : "[SAI / WRONG] ";
        const std::string entry = " " + std::to_string(index++) + ". " + statusTag + " " + wordText +
                                  " (Hộp / Box " + std::to_string(rec.getPreviousBox()) + " -> " +
                                  std::to_string(rec.getNewBox()) + ")";
        MenuRenderer::printTextLine(entry);
        historyCopy.pop();
    }

    MenuRenderer::printBorder('=');
}
