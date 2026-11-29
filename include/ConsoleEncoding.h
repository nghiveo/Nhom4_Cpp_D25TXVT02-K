/* ============================================================================
 * FILE   : include/ConsoleEncoding.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 6 (chỉ TV6 được sửa file này)
 * TÍNH NĂNG: Hiển thị & nhập tiếng Việt (UTF-8) trên console Windows
 * HIỆN THỰC TẠI: src/ConsoleEncoding.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * ----------------------------------------------------------------------------
 * RAII: tạo 1 đối tượng ở đầu main(); constructor cài đặt, destructor khôi phục mọi thứ.
 * ==========================================================================*/
#ifndef CONSOLE_ENCODING_H
#define CONSOLE_ENCODING_H

#include <streambuf>

class ConsoleEncoding {
    // ========================================================================
    // TODO [TV6] (1) THUỘC TÍNH trong vùng  private:
    //   | originalCoutBuffer     | std::streambuf* | Buffer gốc của std::cout (để khôi phục)
    //   | originalCerrBuffer     | std::streambuf* | Buffer gốc của std::cerr
    //   | originalCinBuffer      | std::streambuf* | Buffer gốc của std::cin
    //   | utf8CoutBuffer         | std::streambuf* | Buffer UTF-8 tự tạo cho cout (SỞ HỮU - phải delete)
    //   | utf8CerrBuffer         | std::streambuf* | Buffer UTF-8 tự tạo cho cerr (SỞ HỮU)
    //   | utf8CinBuffer          | std::streambuf* | Buffer UTF-8 tự tạo cho cin  (SỞ HỮU)
    //   | originalOutputCodePage | unsigned int    | Code page xuất gốc của console Windows
    //   | originalInputCodePage  | unsigned int    | Code page nhập gốc
    //
    // TODO [TV6] (2) CONSTRUCTOR / DESTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ (main.cpp gọi):
    //     ConsoleEncoding();
    //     ~ConsoleEncoding();
    //     ConsoleEncoding(const ConsoleEncoding&) = delete;              // CẤM copy (RAII)
    //     ConsoleEncoding& operator=(const ConsoleEncoding&) = delete;
    // ========================================================================
public:
    // Hides/shows typed characters (used when entering an API key).
    static bool setInputEcho(bool enabled);

    // True when stdin is an interactive console/terminal (not a pipe or file).
    static bool isInteractiveInput();
};

#endif // CONSOLE_ENCODING_H
