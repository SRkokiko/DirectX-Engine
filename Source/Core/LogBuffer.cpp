#include "Globals.h"
#include "LogBuffer.h"

#include <chrono>

LogBuffer& LogBuffer::get()
{
    static LogBuffer instance;
    return instance;
}

void LogBuffer::add(LogLevel level, const char* file, int line, const char* text)
{
    static const auto start = std::chrono::steady_clock::now();
    double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    // Keep only the file name: the full path is noise in the view
    const char* name = file;
    for (const char* c = file; *c; ++c)
        if (*c == '\\' || *c == '/')
            name = c + 1;

    std::lock_guard<std::mutex> lock(mutex);
    entries.push_back({ level, seconds, name, line, text });
    if (entries.size() > MAX_ENTRIES)
        entries.pop_front();
}

void LogBuffer::clear()
{
    std::lock_guard<std::mutex> lock(mutex);
    entries.clear();
}
