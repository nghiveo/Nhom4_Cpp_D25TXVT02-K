/* ============================================================================
 * FILE   : include/Word.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 1 (chỉ TV1 được sửa file này)
 * TÍNH NĂNG: Phân loại từ vựng - abstract class Word và 3 lớp con
 * HIỆN THỰC TẠI: src/Word.cpp
 * ----------------------------------------------------------------------------
 * QUY ƯỚC CHUNG CHO MỌI HEADER CỦA DỰ ÁN (để 6 thành viên code khớp nhau)
 *   1. Các hàm public ĐÃ KHAI BÁO SẴN là "hợp đồng" (contract) giữa các thành viên:
 *      KHÔNG đổi tên, kiểu trả về, tham số, const.
 *   2. Phần THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR đã bị xóa: chủ file phải tự khai báo
 *      ĐÚNG tên / kiểu / chữ ký trong mục TODO. Thành viên khác sẽ gọi constructor theo
 *      đúng chữ ký này - nếu sai, code của họ sẽ không biên dịch được khi merge vào dev.
 *   3. Được phép thêm hàm/thuộc tính PRIVATE phụ trợ nếu cần (không ảnh hưởng người khác).
 * ==========================================================================*/
#ifndef WORD_H
#define WORD_H

#include <string>
#include <vector>

// Nguồn gốc của 1 từ (đã cho sẵn - dùng chung cho cả nhóm, KHÔNG sửa).
enum class WordSource {
    LocalDatabase,   // data/vocabulary_db.txt (kho dữ liệu cục bộ)
    GeminiAI         // Tra cứu qua Google Gemini API, lưu trong data/gemini_words.json
};

class Word {
    // ========================================================================
    // TODO [TV1] (1) KHAI BÁO THUỘC TÍNH trong vùng  protected:
    //   (protected để 3 lớp con dùng trực tiếp; bên ngoài chỉ truy cập qua getter/setter)
    //   | Tên thuộc tính      | Kiểu                       | Ý nghĩa
    //   |---------------------|----------------------------|-------------------------------------------
    //   | english             | std::string                | Từ/cụm từ tiếng Anh (headword)
    //   | vietnamese          | std::string                | Nghĩa tiếng Việt (nhiều nghĩa cách nhau "," hoặc ";")
    //   | pronunciation       | std::string                | Phiên âm IPA, ví dụ /ˈhæp.i/
    //   | exampleSentence     | std::string                | Câu ví dụ tiếng Anh
    //   | exampleTranslation  | std::string                | Bản dịch tiếng Việt của câu ví dụ (có thể rỗng)
    //   | synonyms            | std::vector<std::string>   | Danh sách từ đồng nghĩa
    //   | leitnerBox          | int                        | Hộp Leitner 1..5 (mức độ thành thạo)
    //   | correctCount        | int                        | Số lần trả lời đúng
    //   | attemptCount        | int                        | Số lần đã ôn/kiểm tra
    //   | source              | WordSource                 | Nguồn: LocalDatabase hoặc GeminiAI
    //   Hằng số hiển thị (protected, dùng trong Word.cpp):
    //     static constexpr size_t DETAIL_LABEL_WIDTH = 25;   // độ rộng cột nhãn
    //     static constexpr size_t DETAIL_VALUE_WIDTH = 49;   // độ rộng cột giá trị
    //
    // TODO [TV1] (2) KHAI BÁO CONSTRUCTOR / DESTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ:
    //     Word(const std::string& eng,
    //          const std::string& vie,
    //          const std::string& pron,
    //          const std::string& example,
    //          const std::vector<std::string>& syns = {},
    //          int box = 1,
    //          int correct = 0,
    //          int attempts = 0);
    //     virtual ~Word();          // BẮT BUỘC là virtual (xóa Word* trỏ tới lớp con an toàn)
    // ========================================================================

protected:
    // Hàm hỗ trợ hiển thị dùng chung cho displayDetailed() của các lớp con (đã khai báo sẵn)
    void printDetailHeader(const std::string& categoryLabel) const;
    static void printDetailField(const std::string& label, const std::string& value);
    void printStudyFields() const;     // example, translation, Leitner box, accuracy, source
    static void printDetailFooter();

    // "TYPE|English|Vietnamese|Pronunciation|Example|Synonyms|Box|Correct|Attempts"
    std::string serializeCommonFields(const std::string& typeCode) const;

public:
    // Getters
    std::string getEnglish() const;
    std::string getVietnamese() const;
    std::string getPronunciation() const;
    std::string getExampleSentence() const;
    std::string getExampleTranslation() const;
    const std::vector<std::string>& getSynonyms() const;
    int getLeitnerBox() const;
    int getCorrectCount() const;
    int getAttemptCount() const;
    WordSource getSource() const;
    bool isFromGemini() const;

    // Setters
    void setEnglish(const std::string& eng);
    void setVietnamese(const std::string& vie);
    void setPronunciation(const std::string& pron);
    void setExampleSentence(const std::string& example);
    void setExampleTranslation(const std::string& translation);
    void setSynonyms(const std::vector<std::string>& syns);
    void addSynonym(const std::string& syn);
    void setLeitnerBox(int box);
    void setStudyStats(int box, int correct, int attempts);
    void setSource(WordSource newSource);

    // Behavior-driven public APIs for Spaced Repetition & Analytics
    void recordReviewResult(bool isCorrect);
    double getAccuracyRate() const;
    bool isWeakWord() const;
    std::string getMasteryLabel() const;        // song ngữ / bilingual
    std::string getSourceLabel() const;         // song ngữ / bilingual
    std::string getCategoryBilingual() const;   // "Từ thông dụng / General Word"

    // Pure virtual methods enforcing Polymorphism & Abstraction
    virtual std::string getCategory() const = 0;      // English name, e.g. "General Word"
    virtual std::string getCategoryVi() const = 0;    // Vietnamese name, e.g. "Từ thông dụng"
    virtual std::string getCategoryCode() const = 0;  // GENERAL / TECHNICAL / IDIOM
    virtual std::string getSpecificSummary() const = 0;
    virtual std::string getStudyHint() const = 0;
    virtual void displayDetailed() const = 0;
    virtual std::string serialize() const = 0;
};

class GeneralWord : public Word {
    // ========================================================================
    // TODO [TV1] (1) THUỘC TÍNH trong vùng  private:
    //   | partOfSpeech | std::string | Từ loại: Noun, Verb, Adjective, Adverb...
    //   | antonym      | std::string | Từ trái nghĩa (có thể rỗng)
    // TODO [TV1] (2) CONSTRUCTOR / DESTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ:
    //     GeneralWord(const std::string& eng,
    //                 const std::string& vie,
    //                 const std::string& pron,
    //                 const std::string& example,
    //                 const std::string& pos,
    //                 const std::string& ant = "",
    //                 const std::vector<std::string>& syns = {},
    //                 int box = 1,
    //                 int correct = 0,
    //                 int attempts = 0);
    //     ~GeneralWord() override;
    // ========================================================================
public:
    std::string getPartOfSpeech() const;
    std::string getAntonym() const;
    void setPartOfSpeech(const std::string& pos);
    void setAntonym(const std::string& ant);

    std::string getCategory() const override;
    std::string getCategoryVi() const override;
    std::string getCategoryCode() const override;
    std::string getSpecificSummary() const override;
    std::string getStudyHint() const override;
    void displayDetailed() const override;
    std::string serialize() const override;
};

class TechnicalTerm : public Word {
    // ========================================================================
    // TODO [TV1] (1) THUỘC TÍNH trong vùng  private:
    //   | domainField | std::string | Lĩnh vực: Software Engineering, AI, Cybersecurity...
    //   | acronym     | std::string | Từ viết tắt: OOP, API, TCP... (có thể rỗng)
    // TODO [TV1] (2) CONSTRUCTOR / DESTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ:
    //     TechnicalTerm(const std::string& eng,
    //                   const std::string& vie,
    //                   const std::string& pron,
    //                   const std::string& example,
    //                   const std::string& domain,
    //                   const std::string& acro = "",
    //                   const std::vector<std::string>& syns = {},
    //                   int box = 1,
    //                   int correct = 0,
    //                   int attempts = 0);
    //     ~TechnicalTerm() override;
    // ========================================================================
public:
    std::string getDomainField() const;
    std::string getAcronym() const;
    void setDomainField(const std::string& domain);
    void setAcronym(const std::string& acro);

    std::string getCategory() const override;
    std::string getCategoryVi() const override;
    std::string getCategoryCode() const override;
    std::string getSpecificSummary() const override;
    std::string getStudyHint() const override;
    void displayDetailed() const override;
    std::string serialize() const override;
};

class Idiom : public Word {
    // ========================================================================
    // TODO [TV1] (1) THUỘC TÍNH trong vùng  private:
    //   | literalMeaning | std::string | Nghĩa đen (dịch từng chữ)
    //   | usageContext   | std::string | Ngữ cảnh dùng: Informal, Business, Daily Conversation...
    // TODO [TV1] (2) CONSTRUCTOR / DESTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ:
    //     Idiom(const std::string& eng,
    //           const std::string& vie,
    //           const std::string& pron,
    //           const std::string& example,
    //           const std::string& literal,
    //           const std::string& context = "Daily Conversation",
    //           const std::vector<std::string>& syns = {},
    //           int box = 1,
    //           int correct = 0,
    //           int attempts = 0);
    //     ~Idiom() override;
    // ========================================================================
public:
    std::string getLiteralMeaning() const;
    std::string getUsageContext() const;
    void setLiteralMeaning(const std::string& literal);
    void setUsageContext(const std::string& context);

    std::string getCategory() const override;
    std::string getCategoryVi() const override;
    std::string getCategoryCode() const override;
    std::string getSpecificSummary() const override;
    std::string getStudyHint() const override;
    void displayDetailed() const override;
    std::string serialize() const override;
};

#endif // WORD_H
