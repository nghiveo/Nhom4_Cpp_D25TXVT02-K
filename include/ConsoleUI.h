#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include "DictionaryManager.h"
#include "StorageHandler.h"
#include "QuizSession.h"
#include "AnalyticsDashboard.h"
#include "GeminiConsoleUI.h"
#include "ConsoleInput.h"
#include <string>
#include <vector>

class ConsoleUI {

private:
    bool saveAllData();
    DictionaryManager dictionary;
    StorageHandler storage;
    GeminiConsoleUI geminiUI;
    bool isRunning;

    // Lookup helpers
    void showSuggestions(const std::vector<Word*>& suggestions) const;

    // Sub-menus
    void printBanner() const;
    void handleLookupMenu();
    void handleExactLookup(LookupDirection direction);
    void handleKeywordSearch();
    void handleSynonymLookup() const;
    void handleLookupHistory() const;
    void handleWordManagementMenu();
    void handleAddWordFlow();
    void handleEditWordFlow();
    void handleDeleteWordFlow();
    void handleLinkSynonymsFlow();
    void handleListWordsFlow() const;
    void handleLeitnerStudyMenu();
    void handleQuizMenu();
    void handleAnalyticsMenu() const;
    void handlePersistenceMenu();

public:
    void initializeSystem();
    void runMainLoop();
    
    ConsoleUI();
    ~ConsoleUI();

};

#endif // CONSOLE_UI_H
