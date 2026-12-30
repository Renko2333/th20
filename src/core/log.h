#pragma once
#include <memory_resource>
#include <string>

class LogInf {
public:
    std::pmr::string text;
    char error;

    LogInf() {
        text.clear();
        error = false;
    }
    const char *addLog(const char *format, ...);
    const char *addLogError(const char *format, ...);
    void Clear() { text.clear(); }
    void Finish();
};

extern LogInf g_Log;
