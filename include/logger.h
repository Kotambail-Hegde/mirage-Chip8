
#pragma once

#include <cstdio>

// ==========================================================
// LOG COLORS
// ==========================================================

#define LOG_COLOR_RESET       "\033[0m"
#define LOG_COLOR_CYAN        "\033[36m"
#define LOG_COLOR_BOLD_CYAN   "\033[1;36m"
#define LOG_COLOR_BOLD_GREEN  "\033[1;32m"
#define LOG_COLOR_BOLD_YELLOW "\033[1;33m"
#define LOG_COLOR_BOLD_RED    "\033[1;31m"
#define LOG_COLOR_BOLD_BLUE   "\033[1;34m"
#define LOG_COLOR_BOLD_MAGENTA "\033[1;35m"

// ==========================================================
// LOGGING
// ==========================================================

#define LOG_PRINT(color, tag, message, ...) \
    do { \
        std::printf(color tag message LOG_COLOR_RESET "\n", ##__VA_ARGS__); \
    } while (0)

#define INSTR(message, ...) \
    LOG_PRINT(LOG_COLOR_CYAN, "[INSTR] ", message, ##__VA_ARGS__)

#define WARN(message, ...) \
    LOG_PRINT(LOG_COLOR_BOLD_YELLOW, "[WARN]  ", message, ##__VA_ARGS__)

#define TODO(message, ...) \
    LOG_PRINT(LOG_COLOR_BOLD_RED, "[TODO]  ", message, ##__VA_ARGS__)

#define INFO(message, ...) \
    LOG_PRINT(LOG_COLOR_BOLD_CYAN, "[INFO]  ", message, ##__VA_ARGS__)

#define EVENT(message, ...) \
    LOG_PRINT(LOG_COLOR_BOLD_GREEN, "[EVENT] ", message, ##__VA_ARGS__)

#define MOREINFO(message, ...) \
    LOG_PRINT(LOG_COLOR_BOLD_BLUE, "[INFO]  ", message, ##__VA_ARGS__)

#define DEBUG(message, ...) \
    LOG_PRINT("", "[DEBUG] ", message, ##__VA_ARGS__)

#define INFRA(message, ...) \
    LOG_PRINT(LOG_COLOR_BOLD_MAGENTA, "[INFRA] ", message, ##__VA_ARGS__)

#define ERROR(message, ...) \
    LOG_PRINT(LOG_COLOR_BOLD_RED, "[ERROR] ", message, ##__VA_ARGS__)
