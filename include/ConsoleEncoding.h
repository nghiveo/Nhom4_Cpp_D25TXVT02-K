#ifndef CONSOLE_ENCODING_H
#define CONSOLE_ENCODING_H

#include <streambuf>

class ConsoleEncoding {
    public:
        // Hides/shows typed characters (used when entering an API key).
        static bool setInputEcho(bool enabled);

        // True when stdin is an interactive console/terminal (not a pipe or file).
        static bool isInteractiveInput();

        ConsoleEncoding();
        ~ConsoleEncoding();
        ConsoleEncoding(const ConsoleEncoding&) = delete;
        ConsoleEncoding& operator=(const ConsoleEncoding&) = delete;

    private:
        std::streambuf* originalCoutBuffer;
        std::streambuf* originalCerrBuffer;
        std::streambuf* originalCinBuffer;
        std::streambuf* utf8CoutBuffer;
        std::streambuf* utf8CerrBuffer;
        std::streambuf* utf8CinBuffer;
        unsigned int originalOutputCodePage;
        unsigned int originalInputCodePage;

};

#endif // CONSOLE_ENCODING_H
