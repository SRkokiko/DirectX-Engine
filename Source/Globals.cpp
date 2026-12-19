#include "Globals.h"
#include "Core/LogBuffer.h"

void logLevel(LogLevel level, const char file[], int line, const char* format, ...)
{
    char tmp_string[4096];
    char tmp_string2[4096];
    va_list ap;

    // Construct the string from variable arguments
    va_start(ap, format);
    vsprintf_s(tmp_string, 4095, format, ap);
    va_end(ap);
    sprintf_s(tmp_string2, 4095, "\n%s(%d) : %s", file, line, tmp_string);
    OutputDebugStringA(tmp_string2);

    LogBuffer::get().add(level, file, line, tmp_string);
}
