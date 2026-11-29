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

// TODO [TV4] Gán 5 thuộc tính bằng member initializer list:
//   wordPtr = w, previousBox = prevB, newBox = newB, wasCorrect = correct, userResponse = resp.
// >>> TODO [TV4] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/QuizSession.h:
//       QuizAnswerRecord::QuizAnswerRecord(Word* w, int prevB, int newB, bool correct, const std::string& resp) : wordPtr(w), ... {}
//       LƯU Ý destructor KHÔNG delete wordPtr (thuộc DictionaryManager):  QuizAnswerRecord::~QuizAnswerRecord() {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

// TODO [TV4] 5 getter trả về đúng thuộc tính.
Word* QuizAnswerRecord::getWord() const { return nullptr; /* TODO [TV4] */ }
int QuizAnswerRecord::getPreviousBox() const { return 1; /* TODO [TV4] */ }
int QuizAnswerRecord::getNewBox() const { return 1; /* TODO [TV4] */ }
bool QuizAnswerRecord::isCorrect() const { return false; /* TODO [TV4] */ }
std::string QuizAnswerRecord::getUserResponse() const { return ""; /* TODO [TV4] */ }

// ============================================================================
//  QuizSession
// ============================================================================

// TODO [TV4] Gán tham chiếu dictionary = dict, totalQuestions = 0, correctAnswers = 0.
//   Tham chiếu BẮT BUỘC phải khởi tạo trong member initializer list.
// >>> TODO [TV4] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/QuizSession.h:
//       QuizSession::QuizSession(DictionaryManager& dict) : dictionary(dict), totalQuestions(0), correctAnswers(0) {}
//       và destructor:  QuizSession::~QuizSession() {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

int QuizSession::getTotalQuestions() const { return 0; /* TODO [TV4] */ }
int QuizSession::getCorrectAnswers() const { return 0; /* TODO [TV4] */ }

// TODO [TV4] Điểm phiên học (%): totalQuestions == 0 -> 0.0; ngược lại correct / total * 100 (ép double).
double QuizSession::getSessionScorePercentage() const {
    return 0.0; // TODO [TV4]
}

// TODO [TV4] Xếp loại theo % (so sánh lần lượt từ cao xuống):
//   >= 90 -> "A+ (Xuất sắc / Master)"
//   >= 80 -> "A  (Giỏi / Excellent)"
//   >= 70 -> "B  (Khá / Good)"
//   >= 50 -> "C  (Trung bình / Fair)"
//   còn lại -> "D  (Cần ôn tập thêm / Needs review)"
std::string QuizSession::calculateLetterGrade(double percentage) const {
    (void)percentage;
    return ""; // TODO [TV4]
}

// TODO [TV4] *** THUẬT TOÁN CHỌN TỪ ƯU TIÊN THEO LEITNER ***
// Chọn tối đa `count` từ để hỏi. targetBox trong [1,5] -> chỉ lấy từ của hộp đó; khác -> toàn bộ kho.
// THUẬT TOÁN (phải nhanh với 100.000+ từ):
//   1. pool = targetBox hợp lệ ? dictionary.getWordsByLeitnerBox(targetBox) : dictionary.getAllWords().
//      pool rỗng -> trả về rỗng.
//   2. Tạo bộ sinh số ngẫu nhiên std::mt19937 với seed = thời gian hiện tại
//      (std::chrono::system_clock::now().time_since_epoch().count()).
//   3. Duyệt pool 1 lần (O(N)), chia 2 nhóm:
//        candidates : từ ĐÃ HỌC (attemptCount > 0 hoặc leitnerBox > 1)
//        unstudied  : từ chưa học lần nào
//   4. std::shuffle(candidates) để thứ tự câu hỏi không lặp lại giữa các lần.
//   5. Lấy mẫu ngẫu nhiên sampleCount = min(unstudied.size(), max(count * 2, 100)) từ trong unstudied
//      (std::uniform_int_distribution), thêm vào candidates nếu chưa có.
//      -> KHÔNG cần sắp xếp cả 100.000 từ mới.
//   6. std::stable_sort(candidates) với lambda: hộp Leitner TĂNG dần; cùng hộp thì
//      getAccuracyRate() TĂNG dần (từ hay sai lên trước).
//   7. Nếu candidates.size() > count -> resize(count). Trả về candidates.
std::vector<Word*> QuizSession::selectLeitnerPriorityWords(size_t count, int targetBox) const {
    (void)count; (void)targetBox;
    return {}; // TODO [TV4]
}

// TODO [TV4] *** CHẾ ĐỘ 1: FLASHCARD TỰ ĐÁNH GIÁ (Leitner) ***
// YÊU CẦU:
//   1. cards = selectLeitnerPriorityWords(cardCount, filterBox). Rỗng -> in
//      "[!] Không có từ vựng nào trong hộp Leitner này để ôn tập / No words in this Leitner box." rồi return.
//   2. Reset totalQuestions = correctAnswers = 0 và làm rỗng answerHistory.
//   3. Với mỗi thẻ (từ) current:
//      a. clearScreen; printTitle("ÔN TẬP LEITNER - FLASHCARD TỰ ĐÁNH GIÁ");
//         dòng trạng thái "Thẻ / Card i/N | Hộp hiện tại / Current box: b/5" (+ thông tin lọc hộp nếu filterBox > 0).
//      b. MẶT TRƯỚC: tiếng Anh + phát âm, loại từ (getCategoryBilingual), gợi ý (getStudyHint).
//      c. Chờ người dùng nhấn ENTER để lật thẻ; nếu gõ 'q' -> thông báo kết thúc sớm và thoát vòng lặp.
//         (std::getline thất bại - hết input - thì return ngay.)
//      d. MẶT SAU: current->displayDetailed()   (Polymorphism - mỗi loại từ hiển thị khác nhau).
//      e. Menu tự đánh giá: [1] Đã nhớ rõ (lên hộp min(5, box+1)) | [2] Chưa nhớ / Quên (về hộp 1) | [0] Kết thúc.
//         - "0": displaySessionSummary() rồi return.
//         - "1"/"2": prevBox = box hiện tại; current->recordReviewResult(nhớ?); newBox = box mới;
//                    totalQuestions++; nhớ thì correctAnswers++; in thông báo kết quả (box cũ -> box mới);
//                    answerHistory.push(QuizAnswerRecord(current, prevBox, newBox, nhớ?, "Remembered"/"Forgot")).
//         - Nhập khác: "[!] Vui lòng nhập 1, 2 hoặc 0" và hỏi lại.
//   4. Hết thẻ (hoặc thoát bằng 'q') -> displaySessionSummary().
void QuizSession::runFlashcardSelfAssessment(size_t cardCount, int filterBox) {
    (void)cardCount; (void)filterBox;
    std::cout << "\n  [TODO - TV4] Chức năng ôn tập flashcard Leitner chưa được hiện thực.\n";
}

// TODO [TV4] *** CHẾ ĐỘ 2: TRẮC NGHIỆM 4 ĐÁP ÁN, TỰ CHẤM ĐIỂM ***
// YÊU CẦU:
//   1. Kho < 4 từ -> in "[!] Cần ít nhất 4 từ vựng để tạo câu hỏi 4 đáp án ..." và return.
//   2. quizWords = selectLeitnerPriorityWords(questionCount, 0); reset điểm + answerHistory.
//   3. Với mỗi target:
//      a. TẠO ĐÁP ÁN NHIỄU (distractor): options = {target}; chọn ngẫu nhiên phần tử trong getAllWords()
//         bằng uniform_int_distribution, thêm nếu chưa có, cho tới khi đủ 4 (tối đa 100 lần thử để tránh treo).
//         -> O(1) mỗi lần chọn, không duyệt cả kho.
//      b. std::shuffle(options); tìm correctIndex = vị trí của target trong options.
//      c. Tiêu đề: "TRẮC NGHIỆM ANH -> VIỆT" hoặc "TRẮC NGHIỆM VIỆT -> ANH"; dòng trạng thái
//         "Câu / Question i/N | <loại từ> | Hộp / Box b".
//      d. englishToVietnamese == true : hỏi nghĩa của từ tiếng Anh, 4 lựa chọn là nghĩa tiếng Việt
//            (cắt ngắn 68 cột bằng StringUtils::truncateToWidth).
//         false : hiển thị nghĩa Việt (wrapText 70 cột), 4 lựa chọn là từ tiếng Anh + phát âm.
//         Luôn in gợi ý getStudyHint(). Nhãn đáp án [A] [B] [C] [D] = 'A' + chỉ số.
//      e. Đọc đáp án (không phân biệt hoa thường). 'q' -> thông báo dừng sớm, displaySessionSummary(), return.
//         Hợp lệ khi là 1 ký tự a..d và nằm trong số đáp án. Không hợp lệ -> báo lỗi, hỏi lại.
//      f. Chấm: isCorrect = (đáp án chọn == 'A' + correctIndex). Gọi target->recordReviewResult(isCorrect),
//         cập nhật điểm, in "[CHÍNH XÁC! / CORRECT!]" hoặc "[SAI! / WRONG!]" + đáp án đúng.
//         In thêm câu ví dụ và bản dịch (nếu có). Push QuizAnswerRecord (userResponse = chữ cái đã chọn).
//      g. "Nhấn [ENTER] để tiếp tục".
//   4. Hết câu -> displaySessionSummary().
void QuizSession::runMultipleChoiceQuiz(size_t questionCount, bool englishToVietnamese) {
    (void)questionCount; (void)englishToVietnamese;
    std::cout << "\n  [TODO - TV4] Chức năng trắc nghiệm chưa được hiện thực.\n";
}

// TODO [TV4] *** CHẾ ĐỘ 3: GÕ TỪ CHỦ ĐỘNG (Active Recall) Việt -> Anh ***
// YÊU CẦU:
//   1. quizWords = selectLeitnerPriorityWords(questionCount, 0); rỗng -> báo "từ điển đang trống" và return.
//   2. Reset điểm + answerHistory.
//   3. Với mỗi target: tiêu đề "GÕ TỪ CHỦ ĐỘNG: NGHĨA VIỆT -> TỪ TIẾNG ANH"; hiển thị nghĩa tiếng Việt,
//      gợi ý, ký tự đầu tiên của đáp án (StringUtils::takeWidth(eng, 1)) và độ dài (StringUtils::displayWidth).
//   4. Đọc câu trả lời (trim). 'q' -> thông báo kết thúc sớm, thoát vòng lặp.
//   5. isCorrect = toLower(nhập) == toLower(english). recordReviewResult(isCorrect); cập nhật điểm.
//      Đúng -> "[CHÍNH XÁC! / CORRECT!]" + box cũ -> mới. Sai -> "[CHƯA ĐÚNG! / NOT QUITE!]" + đáp án,
//      câu ví dụ, bản dịch, "Hộp / Box: x -> 1".
//   6. Push QuizAnswerRecord (userResponse = chuỗi đã gõ); "Nhấn [ENTER] để tiếp tục".
//   7. Kết thúc -> displaySessionSummary().
void QuizSession::runTypingQuiz(size_t questionCount) {
    (void)questionCount;
    std::cout << "\n  [TODO - TV4] Chức năng gõ từ chủ động chưa được hiện thực.\n";
}

// TODO [TV4] Bảng tổng kết cuối phiên.
// YÊU CẦU:
//   1. clearScreen; printTitle("KẾT QUẢ PHIÊN HỌC / KIỂM TRA").
//   2. totalQuestions == 0 -> in "Chưa có câu hỏi nào được hoàn thành..." ; printBorder('='); return.
//   3. In: Tổng số câu, Số câu đúng, Số câu sai, Tỷ lệ chính xác (1 chữ số thập phân + "%"),
//      Xếp loại (calculateLetterGrade).
//   4. "LỊCH SỬ TRẢ LỜI (MỚI -> CŨ)": COPY answerHistory sang stack tạm (hàm là const), rồi top()/pop()
//      và in mỗi dòng: " 1. [ĐÚNG / RIGHT] cat (Hộp / Box 2 -> 3)"  hoặc  "[SAI / WRONG]  ...".
//   5. printBorder('=').
void QuizSession::displaySessionSummary() const {
    // TODO [TV4]
}
