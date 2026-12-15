/* ============================================================================
 * FILE   : src/GeminiConsoleUI.cpp
 * MODULE : GeminiConsoleUI - giao diện & luồng tra cứu Gemini AI trên console
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 5 - Tính năng "Tra cứu thông minh bằng Gemini AI (mở rộng)"
 * ----------------------------------------------------------------------------
 * VAI TRÒ
 *   Lớp này gói GeminiClient (TV5) + GeminiWordStore (TV3) và cung cấp cho ConsoleUI (TV6)
 *   các hàm public đã khai báo trong include/GeminiConsoleUI.h. ConsoleUI chỉ GỌI các hàm này.
 *
 * DÙNG CHUNG
 *   - Nhập liệu : ConsoleInput::promptYesNo / promptSecret / promptOptionalString / promptInt /
 *                 promptNonEmptyString / waitForEnter   (lớp của TV6)
 *   - Giao diện : MenuRenderer::printTitle / printTextLine / printItem / printBorder / choicePrompt,
 *                 MenuRenderer::INNER_WIDTH (lớp của TV6); StringUtils (TV2)
 *   - Thông báo : "[v]" thành công, "[!]" lỗi, "[i]" thông tin, "[*]" đang xử lý; song ngữ Việt / Anh.
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR trong include/GeminiConsoleUI.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng thứ tự, đúng chữ ký) rồi mới định nghĩa ở file này.
 *
 * GIT: nhánh  feature/gemini-ai  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/GeminiConsoleUI.h"
#include "../include/ConsoleInput.h"
#include "../include/MenuRenderer.h"
#include "../include/StringUtils.h"
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {

void printWrapped(const std::string& prefix, const std::string& text, size_t width = 70) {
    for (const std::string& line : StringUtils::wrapText(text, width)) {
        std::cout << prefix << line << "\n";
    }
}

} // namespace

GeminiConsoleUI::GeminiConsoleUI(DictionaryManager& dict,
                                 const std::string& configPath,
                                 const std::string& wordsPath)
    : dictionary(dict), gemini(configPath), geminiStore(wordsPath) {}

void GeminiConsoleUI::initialize() {
    if (!gemini.loadSettings()) {
        gemini.saveSettings();
    }

    int aiWords = geminiStore.load(dictionary);
    if (aiWords < 0) {
        std::cout << "  [!] " << geminiStore.getLastError() << "\n";
    } else if (aiWords > 0) {
        std::cout << "  [v] Đã tải / Loaded " << aiWords
                  << " từ tra qua Gemini AI / Gemini AI words <- '"
                  << geminiStore.getFilePath() << "'.\n";
    }
}

bool GeminiConsoleUI::saveWords() {
    bool ok = geminiStore.save(dictionary);
    if (!ok) {
        std::cout << "  [!] Lỗi khi ghi file / Error writing '" << geminiStore.getFilePath() << "'.\n";
    }
    return ok;
}

int GeminiConsoleUI::reloadWords() {
    return geminiStore.load(dictionary);
}

std::string GeminiConsoleUI::getWordsFilePath() const {
    return geminiStore.getFilePath();
}

std::string GeminiConsoleUI::statusText() const {
    if (!gemini.isConfigured()) {
        if (!gemini.getApiKeyProblem().empty()) {
            return "Gemini AI: API key không hợp lệ -> [7]";
        }
        return "Gemini AI: Chưa cấu hình -> [7]";
    }
    return std::string("Gemini AI: ") +
           (gemini.isAutoLookupEnabled() ? "Tự động" : "Hỏi trước") +
           " (" + gemini.getModel() + ")";
}

void GeminiConsoleUI::printSetupHint() const {
    std::string problem = gemini.getApiKeyProblem();
    if (!problem.empty()) {
        printWrapped("  [!] ", problem, 70);
    }
    std::cout << "  [i] Chưa cấu hình Gemini API key / Gemini API key is not configured.\n"
              << "      -> Vào menu chính [7] Cài đặt Gemini AI để nhập API key,\n"
              << "         hoặc đặt biến môi trường GEMINI_API_KEY.\n";
}

Word* GeminiConsoleUI::lookupWithFallback(const std::string& query,
                                          LookupDirection direction,
                                          bool hasLocalSuggestions) {
    if (!gemini.isConfigured()) {
        printSetupHint();
        return nullptr;
    }

    if (hasLocalSuggestions || !gemini.isAutoLookupEnabled()) {
        std::string prompt = "  >> Tra \"" + query + "\" bằng Gemini AI? / Look it up with Gemini AI? (y/n): ";
        if (!ConsoleInput::promptYesNo(prompt)) {
            return nullptr;
        }
    } else {
        std::cout << "  [*] Không có trong kho dữ liệu -> tự động tra qua Gemini AI...\n";
    }

    std::string activeModel = gemini.getModel();
    std::cout << "  [*] Đang gửi yêu cầu tới Gemini (" << activeModel << "), vui lòng chờ...\n";
    if (StringUtils::toLower(activeModel).find("pro") != std::string::npos) {
        std::cout << "  [i] Model Pro đang suy luận, quá trình này có thể mất 10-30 giây...\n";
    }

    GeminiLookupResult result = gemini.lookupWord(query, direction);
    if (!result.getNotice().empty()) {
        printWrapped("  ", result.getNotice(), 70);
    }

    if (!result.isSuccess()) {
        printWrapped("  [!] ", result.getErrorMessage(), 70);
        return nullptr;
    }

    if (!result.isFound()) {
        std::cout << "  [!] Gemini xác định \"" << query
                  << "\" không phải từ/cụm từ hợp lệ / not a valid word or phrase.\n";
        return nullptr;
    }

    const Word* parsed = result.getWord();
    std::string headword = parsed != nullptr ? parsed->getEnglish() : "";
    Word* existing = headword.empty() ? nullptr : dictionary.findExactEnglish(headword);
    if (existing != nullptr) {
        if (dictionary.addAlias(query, headword)) {
            if (saveWords()) {
                std::cout << "  [v] Đã ghi nhớ bí danh / Saved alias: \""
                          << query << "\" -> \"" << headword << "\".\n";
            }
        }
        dictionary.recordLookupHistory("[Gemini AI] " + query + " => " + headword);
        existing->displayDetailed();
        return existing;
    }

    Word* created = result.releaseWord();
    if (!dictionary.addWord(created)) {
        std::cout << "  [!] Không thể thêm từ \"" << headword
                  << "\" vào kho dữ liệu / Failed to add word.\n";
        return nullptr;
    }

    geminiStore.recordLookup(headword, query, GeminiClient::directionCode(direction), result.getModel());
    dictionary.addAlias(query, headword);
    if (saveWords()) {
        std::cout << "  [v] Đã lưu từ mới từ Gemini AI vào '" << geminiStore.getFilePath() << "'.\n";
    }

    dictionary.recordLookupHistory("[Gemini AI] " + query + " => " + headword);
    Word* stored = dictionary.findExactEnglish(headword);
    if (stored != nullptr) {
        stored->displayDetailed();
    }
    return stored;
}

void GeminiConsoleUI::showSavedWordsMenu() const {
    std::vector<Word*> aiWords = dictionary.getWordsBySource(WordSource::GeminiAI);
    MenuRenderer::printTitle("CÁC TỪ ĐÃ TRA QUA GEMINI AI", '-');
    std::cout << "  File: " << geminiStore.getFilePath()
              << " | " << aiWords.size() << " từ"
              << " | " << dictionary.getAliases().size() << " bí danh\n";

    if (aiWords.empty()) {
        std::cout << "  [i] Chưa có từ nào được tra qua Gemini AI.\n";
        ConsoleInput::waitForEnter();
        return;
    }

    MenuRenderer::printBorder('-');
    for (size_t i = 0; i < aiWords.size(); ++i) {
        const Word* w = aiWords[i];
        std::string created = geminiStore.getLookupField(w->getEnglish(), "created_at");
        std::string dateStr = created.size() >= 10 ? created.substr(0, 10) : "-";
        std::string row = StringUtils::padLeft(std::to_string(i + 1), 3) + " " +
                          StringUtils::fitWidth(w->getEnglish(), 20) + " " +
                          StringUtils::fitWidth(w->getVietnamese(), 36) + " " +
                          StringUtils::fitWidth(dateStr, 10);
        std::cout << "  | " << StringUtils::fitWidth(row, MenuRenderer::INNER_WIDTH - 2) << " |\n";
    }
    MenuRenderer::printBorder('-');

    std::string input = ConsoleInput::promptOptionalString(
        "  >> Nhập STT để xem chi tiết (Enter để quay lại): ");
    if (input.empty()) {
        return;
    }

    try {
        size_t pos = 0;
        unsigned long idx = std::stoul(input, &pos);
        if (pos == input.size() && idx >= 1 && idx <= aiWords.size()) {
            const Word* selected = aiWords[idx - 1];
            selected->displayDetailed();
            std::string origQuery = geminiStore.getLookupField(selected->getEnglish(), "query");
            std::string usedModel = geminiStore.getLookupField(selected->getEnglish(), "model");
            if (!origQuery.empty() || !usedModel.empty()) {
                std::cout << "  [i] Từ khóa gốc / Query: \"" << origQuery
                          << "\" | Model: " << usedModel << "\n";
            }
            ConsoleInput::waitForEnter();
        }
    } catch (const std::exception&) {
        // Ignore invalid non-numeric input
    }
}

void GeminiConsoleUI::showSettingsMenu() {
    while (std::cin.good()) {
        StringUtils::clearScreen();
        MenuRenderer::printTitle("CÀI ĐẶT GEMINI AI / GEMINI AI SETTINGS", '=');

        std::string problem = gemini.getApiKeyProblem();
        if (gemini.isConfigured()) {
            MenuRenderer::printTextLine("Trạng thái      : Đã cấu hình / Configured");
        } else if (!problem.empty()) {
            MenuRenderer::printTextLine("Trạng thái      : API key không hợp lệ / Invalid API key");
            printWrapped("  [!] ", problem, 70);
        } else {
            MenuRenderer::printTextLine("Trạng thái      : Chưa cấu hình / Not configured");
        }

        MenuRenderer::printTextLine("API key         : " + gemini.getMaskedApiKey());
        MenuRenderer::printTextLine("Nguồn key       : " + gemini.getApiKeySource());
        MenuRenderer::printTextLine("Model chính     : " + gemini.getModel());
        MenuRenderer::printTextLine("Model dự phòng  : " +
                                    (gemini.getFallbackModel().empty() ? std::string("TẮT") : gemini.getFallbackModel()));
        MenuRenderer::printTextLine(std::string("Tự động tra     : ") +
                                    (gemini.isAutoLookupEnabled() ? "BẬT (tra ngay)" : "TẮT (hỏi trước)"));
        MenuRenderer::printTextLine("File lưu từ AI  : " + geminiStore.getFilePath() +
                                    " (" + std::to_string(dictionary.countBySource(WordSource::GeminiAI)) + " từ)");

        MenuRenderer::printBorder('-');
        MenuRenderer::printItem("1", "Nhập / thay API key");
        MenuRenderer::printItem("2", "Đổi model chính (Primary model)");
        MenuRenderer::printItem("3", "Bật / tắt tự động tra khi thiếu từ");
        MenuRenderer::printItem("4", "Kiểm tra kết nối (Test connection)");
        MenuRenderer::printItem("5", "Xem các từ đã lưu từ Gemini AI");
        MenuRenderer::printItem("6", "Xóa API key đã lưu trong file");
        MenuRenderer::printItem("7", "Đổi model dự phòng (Fallback model)");
        MenuRenderer::printItem("0", "Quay lại / Back");
        MenuRenderer::printBorder('=');

        int choice = ConsoleInput::promptInt(MenuRenderer::choicePrompt(0, 7), 0, 7);
        if (!std::cin.good() || choice == 0) {
            break;
        }

        switch (choice) {
            case 1: {
                std::cout << "\n  [i] Lấy API key miễn phí tại: https://aistudio.google.com/apikey\n";
                std::string newKey = ConsoleInput::promptSecret("  >> Nhập Gemini API key (Enter để hủy): ");
                if (newKey.empty()) {
                    std::cout << "  [i] Đã hủy / Cancelled.\n";
                    ConsoleInput::waitForEnter();
                    break;
                }
                if (!gemini.setStoredApiKey(newKey)) {
                    std::cout << "  [!] API key không đúng định dạng (độ dài 20-200, không chứa khoảng trắng hay '...').\n";
                    ConsoleInput::waitForEnter();
                    break;
                }
                if (gemini.saveSettings()) {
                    std::cout << "  [v] Đã lưu API key (" << gemini.getMaskedApiKey() << ") vào '"
                              << gemini.getConfigPath() << "'.\n";
                } else {
                    std::cout << "  [!] Không ghi được file cấu hình '" << gemini.getConfigPath() << "'.\n";
                }
                std::string source = gemini.getApiKeySource();
                if (StringUtils::startsWith(source, "Biến môi trường")) {
                    std::cout << "  [i] Lưu ý: " << source << " đang được ưu tiên dùng trước file cấu hình.\n";
                }
                std::cout << "  [*] Đang kiểm tra kết nối tới Gemini...\n";
                std::string connMsg;
                bool ok = gemini.testConnection(connMsg);
                printWrapped(ok ? "  [v] " : "  [!] ", connMsg, 72);
                ConsoleInput::waitForEnter();
                break;
            }
            case 2: {
                std::cout << "\n  Các model gợi ý:\n"
                          << "    [1] gemini-3.8-flash (mặc định, nhanh)\n"
                          << "    [2] gemini-3.6-flash\n"
                          << "    [3] gemini-3.5-flash-lite (nhẹ, tiết kiệm quota)\n"
                          << "    [4] gemini-pro-latest\n"
                          << "    [5] gemini-3.1-pro-preview\n"
                          << "    [6] Tự nhập tên model khác\n"
                          << "    [0] Hủy\n";
                int mChoice = ConsoleInput::promptInt(MenuRenderer::choicePrompt(0, 6), 0, 6);
                std::string nextModel;
                if (mChoice == 1) nextModel = "gemini-3.8-flash";
                else if (mChoice == 2) nextModel = "gemini-3.6-flash";
                else if (mChoice == 3) nextModel = "gemini-3.5-flash-lite";
                else if (mChoice == 4) nextModel = "gemini-pro-latest";
                else if (mChoice == 5) nextModel = "gemini-3.1-pro-preview";
                else if (mChoice == 6) {
                    nextModel = ConsoleInput::promptOptionalString("  >> Nhập tên model (Enter để hủy): ");
                }
                if (nextModel.empty()) {
                    break;
                }
                if (!gemini.setModel(nextModel)) {
                    std::cout << "  [!] Tên model không hợp lệ / Invalid model name.\n";
                } else if (gemini.saveSettings()) {
                    std::cout << "  [v] Đã đổi model chính sang: " << gemini.getModel() << "\n";
                } else {
                    std::cout << "  [!] Đã đổi model nhưng lỗi khi lưu file cấu hình.\n";
                }
                ConsoleInput::waitForEnter();
                break;
            }
            case 3: {
                gemini.setAutoLookup(!gemini.isAutoLookupEnabled());
                if (gemini.saveSettings()) {
                    std::cout << "  [v] Đã " << (gemini.isAutoLookupEnabled() ? "BẬT" : "TẮT")
                              << " chế độ tự động tra qua Gemini AI.\n";
                } else {
                    std::cout << "  [!] Lỗi khi lưu file cấu hình.\n";
                }
                ConsoleInput::waitForEnter();
                break;
            }
            case 4: {
                std::cout << "\n  [*] Đang kiểm tra kết nối với model '" << gemini.getModel() << "'...\n";
                std::string message;
                bool ok = gemini.testConnection(message);
                printWrapped(ok ? "  [v] " : "  [!] ", message, 72);
                ConsoleInput::waitForEnter();
                break;
            }
            case 5: {
                showSavedWordsMenu();
                break;
            }
            case 6: {
                if (!gemini.hasStoredApiKey()) {
                    std::cout << "\n  [i] Không có API key nào đang lưu trong file '"
                              << gemini.getConfigPath() << "'.\n";
                } else if (ConsoleInput::promptYesNo("  >> Xóa API key khỏi file cấu hình? (y/n): ")) {
                    gemini.clearStoredApiKey();
                    if (gemini.saveSettings()) {
                        std::cout << "  [v] Đã xóa API key khỏi file cấu hình.\n";
                    } else {
                        std::cout << "  [!] Lỗi khi lưu file cấu hình.\n";
                    }
                }
                ConsoleInput::waitForEnter();
                break;
            }
            case 7: {
                std::cout << "\n  Chọn model dự phòng:\n"
                          << "    [1] gemini-3.5-flash-lite (mặc định)\n"
                          << "    [2] gemini-3.8-flash\n"
                          << "    [3] Tắt model dự phòng (\"\")\n"
                          << "    [4] Tự nhập tên model khác\n"
                          << "    [0] Hủy\n";
                int fbChoice = ConsoleInput::promptInt(MenuRenderer::choicePrompt(0, 4), 0, 4);
                if (fbChoice == 0) {
                    break;
                }
                std::string nextFb;
                bool validInput = true;
                if (fbChoice == 1) nextFb = "gemini-3.5-flash-lite";
                else if (fbChoice == 2) nextFb = "gemini-3.8-flash";
                else if (fbChoice == 3) nextFb = "";
                else if (fbChoice == 4) {
                    nextFb = ConsoleInput::promptOptionalString("  >> Nhập tên model dự phòng (Enter = tắt): ");
                } else {
                    validInput = false;
                }
                if (!validInput) {
                    break;
                }
                if (!gemini.setFallbackModel(nextFb)) {
                    std::cout << "  [!] Tên model dự phòng không hợp lệ / Invalid fallback model.\n";
                } else if (gemini.saveSettings()) {
                    std::cout << "  [v] Model dự phòng: "
                              << (gemini.getFallbackModel().empty() ? "ĐÃ TẮT" : gemini.getFallbackModel()) << "\n";
                } else {
                    std::cout << "  [!] Lỗi khi lưu file cấu hình.\n";
                }
                ConsoleInput::waitForEnter();
                break;
            }
            default:
                break;
        }
    }
}
