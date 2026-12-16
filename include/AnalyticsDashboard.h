#ifndef ANALYTICS_DASHBOARD_H
#define ANALYTICS_DASHBOARD_H

#include "DictionaryManager.h"
#include <vector>
#include <string>

class AnalyticsDashboard {
private:
    const DictionaryManager& dictionary;

    std::string buildProgressBar(int count, int total, int barWidth = 25) const;

public:
    explicit AnalyticsDashboard(const DictionaryManager& dict);
    ~AnalyticsDashboard();

    double computeOverallAccuracy() const;
    int computeTotalAttempts() const;
    int computeTotalCorrect() const;
    std::vector<Word*> identifyWeakWords() const;
    std::vector<Word*> identifyMasteredWords() const;

    void renderFullDashboard() const;
    void renderLeitnerBoxOverview() const;
    void renderWeakWordsReport() const;
};

#endif // ANALYTICS_DASHBOARD_H
