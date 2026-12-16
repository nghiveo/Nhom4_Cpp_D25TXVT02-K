#include "../include/ConsoleUI.h"
#include "../include/ConsoleEncoding.h"

int main() {
    // Bật hiển thị/nhập tiếng Việt UTF-8 trên console / Enable Vietnamese UTF-8 console I/O
    ConsoleEncoding consoleEncoding;

    ConsoleUI app;
    app.runMainLoop();
    return 0;
}
