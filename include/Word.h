#ifndef WORD_H
#define WORD_H

#include <string>
#include <vector>

enum class WordSource {
    LocalDatabase, 
    GeminiAI
};

class Word {
    protected:
        void printDetailHeader(const std::string& categoryLabel) const;
        static void printDetailField(const std::string& label, const std::string& value);
        void printStudyFields() const;
        static void printDetailFooter();
        std::string english;
        std::string vietnamese;
        std::string pronunciation;
        std::string exampleSentence;
        std::string exampleTranslation;
        std::vector<std::string> synonyms;
        int leitnerBox;
        int correctCount;
        int attemptCount;
        WordSource source;
        static constexpr size_t DETAIL_LABEL_WIDTH = 25;  // độ rộng cột nhãn
        static constexpr size_t DETAIL_VALUE_WIDTH = 49;  // độ rộng cột giá trị

        std::string serializeCommonFields(const std::string& typeCode) const;

    public:
        Word(const std::string& eng,
            const std::string& vie,
            const std::string& pron,
            const std::string& example,
            const std::vector<std::string>& syns = {},
            int box = 1,
            int correct = 0,
            int attempts = 0);
        virtual ~Word();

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

        void recordReviewResult(bool isCorrect);
        double getAccuracyRate() const;
        bool isWeakWord() const;
        std::string getMasteryLabel() const;        
        std::string getSourceLabel() const;
        std::string getCategoryBilingual() const;

        virtual std::string getCategory() const = 0;
        virtual std::string getCategoryVi() const = 0;
        virtual std::string getCategoryCode() const = 0;
        virtual std::string getSpecificSummary() const = 0;
        virtual std::string getStudyHint() const = 0;
        virtual void displayDetailed() const = 0;
        virtual std::string serialize() const = 0;
};

class GeneralWord : public Word {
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

        GeneralWord(const std::string& eng,
                    const std::string& vie,
                    const std::string& pron,
                    const std::string& example,
                    const std::string& pos,
                    const std::string& ant = "",
                    const std::vector<std::string>& syns = {},
                    int box = 1,
                    int correct = 0,
                    int attempts = 0);

        ~GeneralWord() override;

    private:
        std::string partOfSpeech;
        std::string antonym;

};

class TechnicalTerm : public Word {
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

        TechnicalTerm(const std::string& eng,
                    const std::string& vie,
                    const std::string& pron,
                    const std::string& example,
                    const std::string& domain,
                    const std::string& acro = "",
                    const std::vector<std::string>& syns = {},
                    int box = 1,
                    int correct = 0,
                    int attempts = 0);

        ~TechnicalTerm() override;

    private:
        std::string domainField;
        std::string acronym;
};

class Idiom : public Word {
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

        Idiom(const std::string& eng,
              const std::string& vie,
              const std::string& pron,
              const std::string& example,
              const std::string& literal,
              const std::string& context = "Daily Conversation",
              const std::vector<std::string>& syns = {},
              int box = 1,
              int correct = 0,
              int attempts = 0);
        
        ~Idiom() override;

    private:
        std::string literalMeaning;
        std::string usageContext;
};

#endif
