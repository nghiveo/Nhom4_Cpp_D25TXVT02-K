/* ============================================================================
 * FILE   : include/FileUtils.h   (header-only, mọi hàm là static)
 * MODULE : Tiện ích file - đường dẫn Unicode, ghi file an toàn (atomic), timestamp
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 3 (cùng StorageHandler và GeminiWordStore)
 * ----------------------------------------------------------------------------
 * VÌ SAO CẦN?
 *   - Trên Windows, mở file có đường dẫn tiếng Việt (VD "D:\App_tiếng anh\...")
 *     bằng std::string thường sẽ lỗi. Phải đổi sang std::filesystem::path bằng u8path.
 *   - Ghi đè trực tiếp lên database có thể làm hỏng file nếu bị mất điện giữa chừng
 *     -> ghi ra file tạm rồi đổi tên (rename) để thay thế trong 1 bước.
 *
 * KIẾN THỨC C++17: std::filesystem (path, exists, create_directories, rename,
 *   copy_file, remove), std::error_code (để hàm KHÔNG ném exception),
 *   std::chrono, std::strftime, std::this_thread::sleep_for.
 *
 * GIT: nhánh  feature/storage  -> Pull Request vào  dev.
 * ==========================================================================*/
#ifndef FILE_UTILS_H
#define FILE_UTILS_H

#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <chrono>
#include <ctime>
#include <thread>

class FileUtils {
public:
    // TODO [TV3] Đổi chuỗi UTF-8 thành std::filesystem::path.
    //   #ifdef _WIN32 -> return std::filesystem::u8path(utf8Path);   (Windows dùng API ký tự rộng)
    //   #else         -> return std::filesystem::path(utf8Path);
    static std::filesystem::path toPath(const std::string& utf8Path) {
#ifdef _WIN32
    return std::filesystem::u8path(utf8Path);
#else
    return std::filesystem::path(utf8Path);
#endif
}
    

    // TODO [TV3] true nếu file/thư mục tồn tại. Dùng overload có std::error_code để không ném exception.
    static bool exists(const std::string& utf8Path) {
       std::error_code ec;
    return std::filesystem::exists(toPath(utf8Path), ec) && !ec;
}

    // TODO [TV3] Tạo thư mục cha của utf8Path nếu chưa có (create_directories, kèm error_code).
    //   VÍ DỤ: "data/backups/a.txt" -> tạo "data/backups".
    static void ensureParentDirectory(const std::string& utf8Path) {
       std::filesystem::path parent = toPath(utf8Path).parent_path();
    if (!parent.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
    }
}

    // TODO [TV3] Đọc toàn bộ file vào out (binary). Không mở được -> false.
    //   GỢI Ý: std::ostringstream buffer; buffer << in.rdbuf();
    //   Nếu 3 byte đầu là UTF-8 BOM (EF BB BF) thì xóa 3 byte này. Thành công -> true.
    static bool readAllText(const std::string& utf8Path, std::string& out) {
    out.clear();
    std::ifstream in(toPath(utf8Path), std::ios::binary);
    if (!in.is_open()) {
        return false;
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    out = buffer.str();
    if (out.size() >= 3 &&
        static_cast<unsigned char>(out[0]) == 0xEF &&
        static_cast<unsigned char>(out[1]) == 0xBB &&
        static_cast<unsigned char>(out[2]) == 0xBF) {
        out.erase(0, 3);
    }
    return true;
}

    // TODO [TV3] Đưa tempPath vào thay thế targetPath. KHÔNG BAO GIỜ được làm mất bản dữ liệu đầy đủ.
    // THUẬT TOÁN:
    //   1. Thử std::filesystem::rename(from, to, ec) tối đa 3 lần; từ lần 2 chờ 100 ms trước khi thử
    //      (trên Windows phần mềm diệt virus có thể khóa file vừa ghi). Thành công -> true.
    //   2. Nếu vẫn lỗi (một số hệ thống không cho rename đè file):
    //        a. Đổi tên file cũ to -> to + ".old". Lỗi -> return false (file cũ còn nguyên).
    //        b. rename(from, to). Thành công -> xóa file ".old", return true.
    //        c. Thất bại -> đổi ".old" về lại tên cũ, return false (dữ liệu mới vẫn còn ở tempPath).
   
        static bool replaceFile(const std::string& tempPath, const std::string& targetPath) {
    std::filesystem::path from = toPath(tempPath);
    std::filesystem::path to = toPath(targetPath);
    std::error_code ec;

    for (int attempt = 0; attempt < 3; ++attempt) {
        if (attempt > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        ec.clear();
        std::filesystem::rename(from, to, ec);
        if (!ec) {
            return true;
        }
    }

    std::error_code checkEc;
    bool hadTarget = std::filesystem::exists(to, checkEc) && !checkEc;
    std::filesystem::path oldPath = toPath(targetPath + ".old");

    if (hadTarget) {
        std::error_code oldEc;
        std::filesystem::rename(to, oldPath, oldEc);
        if (oldEc) {
            return false;
        }
    }

    ec.clear();
    std::filesystem::rename(from, to, ec);
    if (!ec) {
        if (hadTarget) {
            std::error_code rmEc;
            std::filesystem::remove(oldPath, rmEc);
        }
        return true;
    }

    if (hadTarget) {
        std::error_code restoreEc;
        std::filesystem::rename(oldPath, to, restoreEc);
    }
    return false;
}
    

    // TODO [TV3] Ghi chuỗi content ra file một cách an toàn:
    //   ensureParentDirectory -> ghi vào utf8Path + ".tmp" (binary | trunc), flush, kiểm tra good()
    //   -> return replaceFile(tempPath, utf8Path).
   
        static bool writeAllTextAtomic(const std::string& utf8Path, const std::string& content){
    ensureParentDirectory(utf8Path);
    std::string tempPath = utf8Path + ".tmp";
    std::ofstream out(toPath(tempPath), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    if (!content.empty()) {
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    }
    out.flush();
    if (!out.good()) {
        out.close();
        std::error_code ec;
        std::filesystem::remove(toPath(tempPath), ec);
        return false;
    }
    out.close();
    return replaceFile(tempPath, utf8Path);
}
        

    // TODO [TV3] Sao chép file (ghi đè nếu đích đã tồn tại: copy_options::overwrite_existing).
    //   Nhớ ensureParentDirectory(đích) trước. Trả về true nếu không có lỗi (!ec).
    static bool copyFile(const std::string& fromPath, const std::string& toPathStr) {
        ensureParentDirectory(toPathStr);
    std::error_code ec;
    std::filesystem::copy_file(
        toPath(fromPath),
        toPath(toPathStr),
        std::filesystem::copy_options::overwrite_existing,
        ec
    );
    return !ec;
    }

    // TODO [TV3] Thời điểm hiện tại theo giờ UTC, định dạng ISO 8601: "2026-11-16T09:30:00Z".
    //   GỢI Ý: std::chrono::system_clock::to_time_t(now); Windows dùng gmtime_s(&tm, &t),
    //          nơi khác dùng gmtime_r(&t, &tm); rồi std::strftime(buf, size, "%Y-%m-%dT%H:%M:%SZ", &tm).
    static std::string currentUtcTimestamp() {
        auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_WIN32)
    if (gmtime_s(&tm, &t) != 0) {
        return "";
    }
#else
    if (gmtime_r(&t, &tm) == nullptr) {
        return "";
    }
#endif
    char buf[32];
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm) == 0) {
        return "";
    }
    return std::string(buf);
    }

    // TODO [TV3] Thời điểm hiện tại theo giờ ĐỊA PHƯƠNG, định dạng "20261116-093000" (dùng đặt tên file backup).
    //   Windows: localtime_s ; nơi khác: localtime_r ; format "%Y%m%d-%H%M%S".
    static std::string currentLocalStamp() {
        auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_WIN32)
    if (localtime_s(&tm, &t) != 0) {
        return "";
    }
#else
    if (localtime_r(&t, &tm) == nullptr) {
        return "";
    }
#endif
    char buf[32];
    if (std::strftime(buf, sizeof(buf), "%Y%m%d-%H%M%S", &tm) == 0) {
        return "";
    }
    return std::string(buf);
} 
};

#endif // FILE_UTILS_H
