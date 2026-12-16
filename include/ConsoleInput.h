#ifndef CONSOLE_INPUT_H
#define CONSOLE_INPUT_H

#include <string>

class ConsoleInput {
public:
    static int promptInt(const std::string& message, int minVal, int maxVal);

    static std::string promptNonEmptyString(const std::string& message);

    static std::string promptOptionalString(const std::string& message);

    // Hỏi dữ liệu bí mật (API key) - không hiện ký tự khi gõ.
    static std::string promptSecret(const std::string& message);

    static bool promptYesNo(const std::string& message);

    // In "Nhấn [ENTER] để tiếp tục..." và chờ.
    static void waitForEnter();
};

#endif // CONSOLE_INPUT_H
