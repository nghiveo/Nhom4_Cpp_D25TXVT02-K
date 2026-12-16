#ifndef QUIZ_SESSION_H
#define QUIZ_SESSION_H

#include "DictionaryManager.h"
#include <vector>
#include <stack>
#include <string>

// Kết quả 1 câu trả lời (để in lịch sử cuối phiên).
class QuizAnswerRecord {
private:
    Word* wordPtr;
    int previousBox;
    int newBox;
    bool wasCorrect;
    std::string userResponse;

public:
    QuizAnswerRecord(Word* w, int prevB, int newB, bool correct, const std::string& resp);
    ~QuizAnswerRecord();

    Word* getWord() const;
    int getPreviousBox() const;
    int getNewBox() const;
    bool isCorrect() const;
    std::string getUserResponse() const;
};

class QuizSession {
private:
    DictionaryManager& dictionary;
    int totalQuestions;
    int correctAnswers;
    std::stack<QuizAnswerRecord> answerHistory;

    std::vector<Word*> selectLeitnerPriorityWords(size_t count, int targetBox = 0) const;
    std::string calculateLetterGrade(double percentage) const;

public:
    explicit QuizSession(DictionaryManager& dict);
    ~QuizSession();

    int getTotalQuestions() const;
    int getCorrectAnswers() const;
    double getSessionScorePercentage() const;

    // 1. Leitner Spaced Repetition Flashcard Self-Assessment
    void runFlashcardSelfAssessment(size_t cardCount, int filterBox = 0);

    void runMultipleChoiceQuiz(size_t questionCount, bool englishToVietnamese = true);

    void runTypingQuiz(size_t questionCount);

    // Display summary report at the end of a quiz session
    void displaySessionSummary() const;
};

#endif // QUIZ_SESSION_H
