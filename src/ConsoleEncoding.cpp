#include "../include/ConsoleEncoding.h"
#include <algorithm>
#include <iostream>
#include <string>
#include <cstring>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

#ifdef _WIN32
namespace {

std::wstring utf8ToWide(const char* data, size_t size) {
    if (data == nullptr || size == 0 || size > static_cast<size_t>(0x7fffffff)) {
        return L"";
    }
    const int byteCount = static_cast<int>(size);
    const int needed = MultiByteToWideChar(CP_UTF8, 0, data, byteCount, nullptr, 0);
    if (needed <= 0) {
        return L"";
    }
    std::wstring out(static_cast<size_t>(needed), L'\0');
    const int written = MultiByteToWideChar(CP_UTF8, 0, data, byteCount, out.data(), needed);
    if (written <= 0) {
        return L"";
    }
    out.resize(static_cast<size_t>(written));
    return out;
}

std::string wideToUtf8(const wchar_t* data, size_t size) {
    if (data == nullptr || size == 0 || size > static_cast<size_t>(0x7fffffff)) {
        return "";
    }
    const int wideCount = static_cast<int>(size);
    const int needed = WideCharToMultiByte(CP_UTF8, 0, data, wideCount, nullptr, 0, nullptr, nullptr);
    if (needed <= 0) {
        return "";
    }
    std::string out(static_cast<size_t>(needed), '\0');
    const int written = WideCharToMultiByte(CP_UTF8, 0, data, wideCount, out.data(), needed, nullptr, nullptr);
    if (written <= 0) {
        return "";
    }
    out.resize(static_cast<size_t>(written));
    return out;
}

size_t completeUtf8Prefix(const std::string& s) {
    const size_t n = s.size();
    if (n == 0) {
        return 0;
    }
    size_t index = n;
    size_t looked = 0;
    while (index > 0 && looked < 4) {
        --index;
        ++looked;
        const unsigned char lead = static_cast<unsigned char>(s[index]);
        if ((lead & 0xC0) == 0x80) {
            continue;
        }
        size_t need = 1;
        if ((lead & 0x80) == 0x00) {
            need = 1;
        } else if ((lead & 0xE0) == 0xC0) {
            need = 2;
        } else if ((lead & 0xF0) == 0xE0) {
            need = 3;
        } else if ((lead & 0xF8) == 0xF0) {
            need = 4;
        } else {
            return index;
        }
        if (n - index >= need) {
            return n;
        }
        return index;
    }
    return n;
}

bool isConsoleHandle(HANDLE handle) {
    if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD mode = 0;
    return GetConsoleMode(handle, &mode) != FALSE;
}

class Utf8ConsoleOutputBuffer : public std::streambuf {
public:
    explicit Utf8ConsoleOutputBuffer(HANDLE console) : handle(console) {}
    ~Utf8ConsoleOutputBuffer() override { flushPending(true); }

protected:
    int_type overflow(int_type ch) override {
        if (traits_type::eq_int_type(ch, traits_type::eof())) {
            return flushPending(false) ? traits_type::not_eof(ch) : traits_type::eof();
        }
        pending.push_back(static_cast<char>(ch));
        if (static_cast<char>(ch) == '\n' || pending.size() >= 8192) {
            if (!flushPending(false)) {
                return traits_type::eof();
            }
        }
        return ch;
    }

    std::streamsize xsputn(const char* s, std::streamsize n) override {
        if (s == nullptr || n <= 0) {
            return 0;
        }
        pending.append(s, static_cast<size_t>(n));
        if (std::memchr(s, '\n', static_cast<size_t>(n)) != nullptr || pending.size() >= 8192) {
            flushPending(false);
        }
        return n;
    }

    int sync() override {
        return flushPending(true) ? 0 : -1;
    }

private:
    bool flushPending(bool force) {
        const size_t count = force ? pending.size() : completeUtf8Prefix(pending);
        if (count == 0) {
            return true;
        }
        const std::wstring wide = utf8ToWide(pending.data(), count);
        size_t offset = 0;
        while (offset < wide.size()) {
            const DWORD chunk = static_cast<DWORD>(std::min<size_t>(8192, wide.size() - offset));
            DWORD written = 0;
            if (WriteConsoleW(handle, wide.data() + offset, chunk, &written, nullptr) == FALSE || written == 0) {
                return false;
            }
            offset += written;
        }
        pending.erase(0, count);
        return true;
    }

    HANDLE handle;
    std::string pending;
};

class Utf8ConsoleInputBuffer : public std::streambuf {
public:
    explicit Utf8ConsoleInputBuffer(HANDLE console)
        : handle(console), pendingHighSurrogate(0), reachedEof(false) {}

protected:
    int_type underflow() override {
        if (gptr() < egptr()) {
            return traits_type::to_int_type(*gptr());
        }
        buffer.clear();
        while (buffer.empty() && !reachedEof) {
            wchar_t chunk[1024];
            DWORD read = 0;
            if (ReadConsoleW(handle, chunk, 1024, &read, nullptr) == FALSE || read == 0) {
                reachedEof = true;
                break;
            }

            std::wstring wide;
            if (pendingHighSurrogate != 0) {
                wide.push_back(pendingHighSurrogate);
                pendingHighSurrogate = 0;
            }
            wide.append(chunk, chunk + read);

            const size_t ctrlZ = wide.find(L'\x1A');
            if (ctrlZ != std::wstring::npos) {
                wide.resize(ctrlZ);
                if (!wide.empty()) {
                    wide.push_back(L'\n');
                }
                reachedEof = true;
            }

            if (!wide.empty()) {
                const wchar_t last = wide.back();
                if (last >= 0xD800 && last <= 0xDBFF) {
                    pendingHighSurrogate = last;
                    wide.pop_back();
                }
            }

            const std::string utf8 = wideToUtf8(wide.data(), wide.size());
            for (char ch : utf8) {
                if (ch != '\r') {
                    buffer.push_back(ch);
                }
            }
        }

        if (buffer.empty()) {
            return traits_type::eof();
        }
        setg(&buffer[0], &buffer[0], &buffer[0] + buffer.size());
        return traits_type::to_int_type(*gptr());
    }

private:
    HANDLE handle;
    std::string buffer;
    wchar_t pendingHighSurrogate;
    bool reachedEof;
};

} // namespace
#endif // _WIN32

ConsoleEncoding::ConsoleEncoding()
    : originalCoutBuffer(nullptr),
      originalCerrBuffer(nullptr),
      originalCinBuffer(nullptr),
      utf8CoutBuffer(nullptr),
      utf8CerrBuffer(nullptr),
      utf8CinBuffer(nullptr),
      originalOutputCodePage(0),
      originalInputCodePage(0) {
#ifdef _WIN32
    originalOutputCodePage = GetConsoleOutputCP();
    originalInputCodePage = GetConsoleCP();
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE outHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE errHandle = GetStdHandle(STD_ERROR_HANDLE);
    HANDLE inHandle = GetStdHandle(STD_INPUT_HANDLE);

    if (isConsoleHandle(outHandle)) {
        std::cout.flush();
        utf8CoutBuffer = new Utf8ConsoleOutputBuffer(outHandle);
        originalCoutBuffer = std::cout.rdbuf(utf8CoutBuffer);
    }
    if (isConsoleHandle(errHandle)) {
        std::cerr.flush();
        utf8CerrBuffer = new Utf8ConsoleOutputBuffer(errHandle);
        originalCerrBuffer = std::cerr.rdbuf(utf8CerrBuffer);
    }
    if (isConsoleHandle(inHandle)) {
        utf8CinBuffer = new Utf8ConsoleInputBuffer(inHandle);
        originalCinBuffer = std::cin.rdbuf(utf8CinBuffer);
    }
#endif
}

ConsoleEncoding::~ConsoleEncoding() {
    std::cout.flush();
    std::cerr.flush();
    if (utf8CoutBuffer != nullptr) {
        std::cout.rdbuf(originalCoutBuffer);
        delete utf8CoutBuffer;
        utf8CoutBuffer = nullptr;
    }
    if (utf8CerrBuffer != nullptr) {
        std::cerr.rdbuf(originalCerrBuffer);
        delete utf8CerrBuffer;
        utf8CerrBuffer = nullptr;
    }
    if (utf8CinBuffer != nullptr) {
        std::cin.rdbuf(originalCinBuffer);
        delete utf8CinBuffer;
        utf8CinBuffer = nullptr;
    }
#ifdef _WIN32
    if (originalOutputCodePage != 0) {
        SetConsoleOutputCP(originalOutputCodePage);
    }
    if (originalInputCodePage != 0) {
        SetConsoleCP(originalInputCodePage);
    }
#endif
}

bool ConsoleEncoding::setInputEcho(bool enabled) {
#ifdef _WIN32
    HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (!isConsoleHandle(handle) || GetConsoleMode(handle, &mode) == FALSE) {
        return false;
    }
    if (enabled) {
        mode |= ENABLE_ECHO_INPUT;
    } else {
        mode &= ~static_cast<DWORD>(ENABLE_ECHO_INPUT);
    }
    return SetConsoleMode(handle, mode) != FALSE;
#else
    if (isatty(STDIN_FILENO) == 0) {
        return false;
    }
    termios attr{};
    if (tcgetattr(STDIN_FILENO, &attr) != 0) {
        return false;
    }
    if (enabled) {
        attr.c_lflag |= ECHO;
    } else {
        attr.c_lflag &= ~ECHO;
    }
    return tcsetattr(STDIN_FILENO, TCSANOW, &attr) == 0;
#endif
}

bool ConsoleEncoding::isInteractiveInput() {
#ifdef _WIN32
    return isConsoleHandle(GetStdHandle(STD_INPUT_HANDLE));
#else
    return isatty(STDIN_FILENO) != 0;
#endif
}
