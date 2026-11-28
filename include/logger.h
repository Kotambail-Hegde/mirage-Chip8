
#pragma once

#include <cstdio>

#define LOG_COLOR_RESET       "\033[0m"
#define LOG_COLOR_CYAN        "\033[36m"
#define LOG_COLOR_BOLD_CYAN   "\033[1;36m"
#define LOG_COLOR_BOLD_GREEN  "\033[1;32m"
#define LOG_COLOR_BOLD_YELLOW "\033[1;33m"
#define LOG_COLOR_BOLD_RED    "\033[1;31m"
#define LOG_COLOR_BOLD_BLUE   "\033[1;34m"
#define LOG_COLOR_BOLD_MAGENTA "\033[1;35m"

#define LOG_LEVEL_QUIET   0
#define LOG_LEVEL_NORMAL  1
#define LOG_LEVEL_VERBOSE 2
#define LOG_LEVEL_DEBUG   3

inline int logLevel = LOG_LEVEL_NORMAL;

#define LOG_PRINT(level, color, tag, message, ...) \
    do { \
        if (logLevel >= (level)) \
            std::printf(color tag message LOG_COLOR_RESET "\n", ##__VA_ARGS__); \
    } while (0)

#define INSTR(message, ...) \
    LOG_PRINT(LOG_LEVEL_VERBOSE, LOG_COLOR_CYAN, "[INSTR] ", message, ##__VA_ARGS__)

#define WARN(message, ...) \
    LOG_PRINT(LOG_LEVEL_NORMAL, LOG_COLOR_BOLD_YELLOW, "[WARN]  ", message, ##__VA_ARGS__)

#define TODO(message, ...) \
    LOG_PRINT(LOG_LEVEL_VERBOSE, LOG_COLOR_BOLD_RED, "[TODO]  ", message, ##__VA_ARGS__)

#define INFO(message, ...) \
    LOG_PRINT(LOG_LEVEL_NORMAL, LOG_COLOR_BOLD_CYAN, "[INFO]  ", message, ##__VA_ARGS__)

#define EVENT(message, ...) \
    LOG_PRINT(LOG_LEVEL_NORMAL, LOG_COLOR_BOLD_GREEN, "[EVENT] ", message, ##__VA_ARGS__)

#define MOREINFO(message, ...) \
    LOG_PRINT(LOG_LEVEL_VERBOSE, LOG_COLOR_BOLD_BLUE, "[INFO]  ", message, ##__VA_ARGS__)

#define DEBUG(message, ...) \
    LOG_PRINT(LOG_LEVEL_DEBUG, "", "[DEBUG] ", message, ##__VA_ARGS__)

#define INFRA(message, ...) \
    LOG_PRINT(LOG_LEVEL_VERBOSE, LOG_COLOR_BOLD_MAGENTA, "[INFRA] ", message, ##__VA_ARGS__)

#define ERROR(message, ...) \
    LOG_PRINT(LOG_LEVEL_QUIET, LOG_COLOR_BOLD_RED, "[ERROR] ", message, ##__VA_ARGS__)
