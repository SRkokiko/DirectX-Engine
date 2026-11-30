#pragma once

#include "Globals.h"

#include <deque>
#include <mutex>
#include <string>

/**
 * @brief In-memory ring buffer of the engine log, filled by log()/LOG() and shown by ViewLog.
 *
 * It is a process-wide singleton because LOG() is a free function with no access to the modules. Thread-safe.
 */
class LogBuffer
{
public:
    struct Entry
    {
        LogLevel level;
        double timeSeconds;     // Since the first access to the buffer
        std::string file;       // File name without the directory
        int line;
        std::string text;
    };

    static LogBuffer& get();

    void add(LogLevel level, const char* file, int line, const char* text);
    void clear();

    /** @brief Calls fn(entries) with the buffer locked; fn must not call LOG(). */
    template<typename F>
    void read(F&& fn)
    {
        std::lock_guard<std::mutex> lock(mutex);
        fn(static_cast<const std::deque<Entry>&>(entries));
    }

private:
    static constexpr size_t MAX_ENTRIES = 5000;

    std::mutex mutex;
    std::deque<Entry> entries;
};
