/* ============================================================================
 * FILE   : include/QuizSession.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 4 (chỉ TV4 được sửa file này)
 * TÍNH NĂNG: Ôn tập Leitner (flashcard) + Quiz tự chấm điểm
 * HIỆN THỰC TẠI: src/QuizSession.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * ==========================================================================*/
#ifndef QUIZ_SESSION_H
#define QUIZ_SESSION_H

#include "DictionaryManager.h"
#include <vector>
#include <stack>
#include <string>

// Kết quả 1 câu trả lời (để in lịch sử cuối phiên).
class QuizAnswerRecord {
    // ========================================================================
    // TODO [TV4] (1) THUỘC TÍNH trong vùng  private:
    //   | wordPtr       | Word*        | Từ được hỏi (KHÔNG sở hữu - không delete)
    //   | previousBox   | int          | Hộp Leitner trước khi trả lời
    //   | newBox        | int          | Hộp Leitner sau khi trả lời
    //   | wasCorrect    | bool         | Trả lời đúng hay sai
    //   | userResponse  | std::string  | Câu trả lời người dùng đã nhập
    //
    // TODO [TV4] (2) CONSTRUCTOR / DESTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ:
    //     QuizAnswerRecord(Word* w, int prevB, int newB, bool correct, const std::string& resp);
    //     ~QuizAnswerRecord();
    // ========================================================================
public:
    Word* getWord() const;
    int getPreviousBox() const;
    int getNewBox() const;
    bool isCorrect() const;
    std::string getUserResponse() const;
};

class QuizSession {
    // ========================================================================
    // TODO [TV4] (1) THUỘC TÍNH trong vùng  private:
    //   | dictionary      | DictionaryManager&               | Tham chiếu tới kho từ (không sở hữu)
    //   | totalQuestions  | int                              | Số câu đã trả lời trong phiên
    //   | correctAnswers  | int                              | Số câu đúng trong phiên
    //   | answerHistory   | std::stack<QuizAnswerRecord>     | Lịch sử trả lời (mới nhất ở đỉnh)
    //
    // TODO [TV4] (2) CONSTRUCTOR / DESTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ
    //   (TV6 tạo: QuizSession session(dictionary);)
    //     explicit QuizSession(DictionaryManager& dict);
    //     ~QuizSession();
    //   LƯU Ý: thuộc tính kiểu tham chiếu BẮT BUỘC khởi tạo trong member initializer list.
    // ========================================================================

private:
    std::vector<Word*> selectLeitnerPriorityWords(size_t count, int targetBox = 0) const;
    std::string calculateLetterGrade(double percentage) const;

public:
    int getTotalQuestions() const;
    int getCorrectAnswers() const;
    double getSessionScorePercentage() const;

    // 1. Leitner Spaced Repetition Flashcard Self-Assessment
    void runFlashcardSelfAssessment(size_t cardCount, int filterBox = 0);

    // 2. Auto-Graded Multiple Choice Quiz (English -> Vietnamese or Vietnamese -> English)
    void runMultipleChoiceQuiz(size_t questionCount, bool englishToVietnamese = true);

    // 3. Auto-Graded Active Recall Typing Quiz (Vietnamese -> English)
    void runTypingQuiz(size_t questionCount);

    // Display summary report at the end of a quiz session
    void displaySessionSummary() const;
};

#endif // QUIZ_SESSION_H
