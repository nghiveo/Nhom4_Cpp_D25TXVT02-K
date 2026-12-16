/* ============================================================================
 * FILE   : src/AnalyticsDashboard.cpp
 * MODULE : AnalyticsDashboard - bảng điều khiển tiến độ & phân tích học tập
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 4 - Tính năng "Học theo Leitner + Quiz tự chấm điểm + Dashboard"
 * ĐỀ BÀI  : Course Project - Topic 3, Business Requirement #7
 *           (Progress Dashboard & Performance Metrics: accuracy %, weak words identification)
 * ----------------------------------------------------------------------------
 * VAI TRÒ
 *   CHỈ ĐỌC dữ liệu (const DictionaryManager&) để thống kê; KHÔNG được sửa từ nào.
 *
 * CÁC CHỈ SỐ CẦN TÍNH
 *   - Tổng số từ, số từ theo loại (GENERAL / TECHNICAL / IDIOM), số từ từ Gemini AI.
 *   - Tổng lượt trả lời (attempts), lượt đúng (correct), độ chính xác trung bình (%).
 *   - Số từ thành thạo (hộp 5), số từ yếu (Word::isWeakWord()).
 *   - Biểu đồ thanh ngang (text progress bar) phân bổ 5 hộp Leitner.
 *   - Danh sách tối đa 30 từ yếu, sắp xếp: hộp tăng dần, rồi độ chính xác tăng dần.
 *
 * GIAO DIỆN: MenuRenderer (printTitle, printTextLine, printBorder) + StringUtils
 *   (fitWidth, padLeft, formatThousands) để các cột thẳng hàng với chữ có dấu.
 *
 * KIẾN THỨC C++17: const reference member, std::sort + lambda, std::ostringstream,
 *   std::fixed / std::setprecision / std::setw, static_cast<double>.
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR trong include/AnalyticsDashboard.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng chữ ký) rồi mới định nghĩa ở file này. Chữ ký constructor là
 *   "hợp đồng" với các thành viên khác - sai chữ ký thì code của họ không biên dịch được.
 *
 * GIT: nhánh  feature/study-quiz-analytics  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/AnalyticsDashboard.h"
#include "../include/StringUtils.h"
#include "../include/MenuRenderer.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <sstream>

AnalyticsDashboard::AnalyticsDashboard(const DictionaryManager& dict)
    : dictionary(dict) {}

AnalyticsDashboard::~AnalyticsDashboard() {}

std::string AnalyticsDashboard::buildProgressBar(int count, int total, int barWidth) const {
    if (barWidth <= 0) {
        return "[]";
    }
    if (total <= 0) {
        return "[" + std::string(static_cast<size_t>(barWidth), '.') + "]";
    }

    const double ratio = static_cast<double>(count) / static_cast<double>(total);
    int filled = static_cast<int>(ratio * static_cast<double>(barWidth));
    if (count > 0 && filled == 0) {
        filled = 1;
    }
    filled = std::clamp(filled, 0, barWidth);

    return "[" + std::string(static_cast<size_t>(filled), '#') +
           std::string(static_cast<size_t>(barWidth - filled), '.') + "]";
}

int AnalyticsDashboard::computeTotalAttempts() const {
    int total = 0;
    for (const Word* w : dictionary.getAllWords()) {
        if (w != nullptr) {
            total += w->getAttemptCount();
        }
    }
    return total;
}

int AnalyticsDashboard::computeTotalCorrect() const {
    int total = 0;
    for (const Word* w : dictionary.getAllWords()) {
        if (w != nullptr) {
            total += w->getCorrectCount();
        }
    }
    return total;
}

double AnalyticsDashboard::computeOverallAccuracy() const {
    const int totalAttempts = computeTotalAttempts();
    if (totalAttempts <= 0) {
        return 0.0;
    }
    const int totalCorrect = computeTotalCorrect();
    return static_cast<double>(totalCorrect) / static_cast<double>(totalAttempts) * 100.0;
}

std::vector<Word*> AnalyticsDashboard::identifyWeakWords() const {
    std::vector<Word*> weakWords;
    for (Word* w : dictionary.getAllWords()) {
        if (w != nullptr && w->isWeakWord()) {
            weakWords.push_back(w);
        }
    }

    std::sort(weakWords.begin(), weakWords.end(), [](const Word* a, const Word* b) {
        if (a->getLeitnerBox() != b->getLeitnerBox()) {
            return a->getLeitnerBox() < b->getLeitnerBox();
        }
        return a->getAccuracyRate() < b->getAccuracyRate();
    });

    return weakWords;
}

std::vector<Word*> AnalyticsDashboard::identifyMasteredWords() const {
    return dictionary.getWordsByLeitnerBox(5);
}

void AnalyticsDashboard::renderLeitnerBoxOverview() const {
    MenuRenderer::printTitle("PHÂN BỔ HỘP GHI NHỚ LEITNER (HỘP 1-5)", '-');

    const std::string labels[5] = {
        "Hộp 1 Mới, ôn mỗi ngày / New, daily",
        "Hộp 2 Sơ cấp, 2 ngày / Every 2 days",
        "Hộp 3 Trung cấp, 4 ngày / Every 4 days",
        "Hộp 4 Nâng cao, hằng tuần / Weekly",
        "Hộp 5 Thành thạo / Mastered"
    };

    const size_t totalWords = dictionary.getTotalWordCount();
    for (int box = 1; box <= 5; ++box) {
        const size_t count = dictionary.getWordsByLeitnerBox(box).size();
        const double pct = (totalWords == 0)
            ? 0.0
            : (static_cast<double>(count) / static_cast<double>(totalWords) * 100.0);

        std::ostringstream pctStream;
        pctStream << std::fixed << std::setprecision(1) << std::setw(5) << pct;

        const std::string line =
            StringUtils::fitWidth(labels[box - 1], 38) + " " +
            buildProgressBar(static_cast<int>(count), static_cast<int>(totalWords), 14) + " " +
            StringUtils::padLeft(StringUtils::formatThousands(count), 7) + " (" +
            pctStream.str() + "%)";

        MenuRenderer::printTextLine(line);
    }

    MenuRenderer::printBorder('-');
}

void AnalyticsDashboard::renderWeakWordsReport() const {
    MenuRenderer::printTitle("DANH SÁCH TỪ YẾU CẦN ƯU TIÊN ÔN TẬP", '-');
    MenuRenderer::printTextLine("Tiêu chí / Criteria: hộp Leitner <= 2 hoặc độ chính xác < 60%");

    const std::vector<Word*> weakWords = identifyWeakWords();
    if (weakWords.empty()) {
        MenuRenderer::printTextLine(
            "Tuyệt vời! Hiện không có từ nào trong nhóm yếu / Great! No weak words found.");
        MenuRenderer::printBorder('-');
        return;
    }

    MenuRenderer::printBorder('-');
    const std::string header =
        StringUtils::fitWidth("STT", 4) + " " +
        StringUtils::fitWidth("English", 26) + " " +
        StringUtils::fitWidth("Loại/Type", 12) + " " +
        StringUtils::fitWidth("Hộp/Box", 9) + " Đúng/Thử - Accuracy";
    MenuRenderer::printTextLine(header);
    MenuRenderer::printBorder('-');

    const size_t maxDisplay = 30;
    const size_t displayCount = std::min(weakWords.size(), maxDisplay);
    for (size_t i = 0; i < displayCount; ++i) {
        const Word* w = weakWords[i];
        if (w == nullptr) {
            continue;
        }

        std::ostringstream accStream;
        accStream << std::fixed << std::setprecision(1) << w->getAccuracyRate()
                  << "% (" << w->getCorrectCount() << "/" << w->getAttemptCount() << ")";

        const std::string row =
            StringUtils::fitWidth(std::to_string(i + 1), 4) + " " +
            StringUtils::fitWidth(w->getEnglish(), 26) + " " +
            StringUtils::fitWidth(w->getCategoryCode(), 12) + " " +
            StringUtils::fitWidth("Box " + std::to_string(w->getLeitnerBox()), 9) + " " +
            accStream.str();
        MenuRenderer::printTextLine(row);
    }

    if (weakWords.size() > maxDisplay) {
        const size_t remaining = weakWords.size() - maxDisplay;
        MenuRenderer::printTextLine(
            "... (Còn / plus " + StringUtils::formatThousands(remaining) +
            " từ yếu khác / more weak words) ...");
    }

    MenuRenderer::printBorder('-');
}

void AnalyticsDashboard::renderFullDashboard() const {
    MenuRenderer::printTitle("BẢNG ĐIỀU KHIỂN TIẾN ĐỘ & PHÂN TÍCH HỌC TẬP");

    const size_t totalWords = dictionary.getTotalWordCount();
    const size_t generalCount = dictionary.getWordsByCategory("GENERAL").size();
    const size_t technicalCount = dictionary.getWordsByCategory("TECHNICAL").size();
    const size_t idiomCount = dictionary.getWordsByCategory("IDIOM").size();
    const size_t geminiCount = dictionary.countBySource(WordSource::GeminiAI);

    MenuRenderer::printTextLine("[1] TỔNG QUAN KHO TỪ VỰNG / VOCABULARY OVERVIEW");
    MenuRenderer::printTextLine(
        "  Tổng số từ / Total words           : " + StringUtils::formatThousands(totalWords));
    MenuRenderer::printTextLine(
        "  Từ thông dụng / General (GENERAL)  : " + StringUtils::formatThousands(generalCount));
    MenuRenderer::printTextLine(
        "  Thuật ngữ / Technical (TECHNICAL)  : " + StringUtils::formatThousands(technicalCount));
    MenuRenderer::printTextLine(
        "  Thành ngữ / Idiom (IDIOM)          : " + StringUtils::formatThousands(idiomCount));
    MenuRenderer::printTextLine(
        "  Nguồn Gemini AI / From Gemini AI   : " + StringUtils::formatThousands(geminiCount));

    MenuRenderer::printBorder('-');

    const int totalAttempts = computeTotalAttempts();
    const int totalCorrect = computeTotalCorrect();
    const double overallAccuracy = computeOverallAccuracy();
    const size_t masteredCount = identifyMasteredWords().size();
    const size_t weakCount = identifyWeakWords().size();

    std::ostringstream accStream;
    accStream << std::fixed << std::setprecision(1) << overallAccuracy << "%";

    const std::string totalWordsText = StringUtils::formatThousands(totalWords);
    MenuRenderer::printTextLine("[2] HIỆU SUẤT HỌC TẬP / LEARNING PERFORMANCE");
    MenuRenderer::printTextLine(
        "  Tổng lượt trả lời / Total attempts : " +
        StringUtils::formatThousands(static_cast<size_t>(std::max(0, totalAttempts))));
    MenuRenderer::printTextLine(
        "  Tổng lượt đúng / Total correct     : " +
        StringUtils::formatThousands(static_cast<size_t>(std::max(0, totalCorrect))));
    MenuRenderer::printTextLine(
        "  Độ chính xác TB / Overall accuracy : " + accStream.str());
    MenuRenderer::printTextLine(
        "  Từ thành thạo / Mastered (Box 5)   : " +
        StringUtils::formatThousands(masteredCount) + "/" + totalWordsText);
    MenuRenderer::printTextLine(
        "  Từ yếu cần ôn / Weak words         : " +
        StringUtils::formatThousands(weakCount) + "/" + totalWordsText);

    renderLeitnerBoxOverview();
    renderWeakWordsReport();
    MenuRenderer::printBorder('=');
}
