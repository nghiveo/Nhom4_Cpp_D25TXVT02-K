/* ============================================================================
 * FILE   : src/main.cpp   (ĐÃ CHO SẴN - điểm khởi động chương trình)
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 6
 * ----------------------------------------------------------------------------
 * main() chỉ làm 2 việc:
 *   1. Tạo đối tượng ConsoleEncoding (RAII) để console hiển thị/nhập tiếng Việt UTF-8.
 *   2. Tạo ConsoleUI và gọi runMainLoop().
 * Mọi logic nằm trong các lớp - KHÔNG viết thêm logic nghiệp vụ vào main().
 * ==========================================================================*/
#include "../include/ConsoleUI.h"
#include "../include/ConsoleEncoding.h"

int main() {
    // Bật hiển thị/nhập tiếng Việt UTF-8 trên console / Enable Vietnamese UTF-8 console I/O
    ConsoleEncoding consoleEncoding;

    ConsoleUI app;
    app.runMainLoop();
    return 0;
}
