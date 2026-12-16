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
    static std::filesystem::path toPath(const std::string& utf8Path) {
#ifdef _WIN32
    return std::filesystem::u8path(utf8Path);
#else
    return std::filesystem::path(utf8Path);
#endif
}
    

    static bool exists(const std::string& utf8Path) {
       std::error_code ec;
    return std::filesystem::exists(toPath(utf8Path), ec) && !ec;
}

    static void ensureParentDirectory(const std::string& utf8Path) {
       std::filesystem::path parent = toPath(utf8Path).parent_path();
    if (!parent.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
    }
}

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
