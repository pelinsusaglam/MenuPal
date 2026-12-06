#define _POSIX_C_SOURCE 200809L

#include "ui.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static void printTypewriter(const char *text, long delayNs) {
    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = delayNs;

    for (size_t i = 0; text[i] != '\0'; i++) {
        putchar(text[i]);
        fflush(stdout);
        nanosleep(&ts, NULL);
    }
}

bool uiShouldUseColor(void) {
    if (getenv("NO_COLOR") != NULL) {
        return false;
    }
    return isatty(fileno(stdout)) != 0;
}

void uiPrintBanner(bool useColor) {
    bool interactive = isatty(fileno(stdout)) != 0;

    if (useColor) {
        printf("\033[2J\033[H");
        printf("%s%s", UI_COLOR_BOLD, UI_COLOR_CYAN);
    }
    printf("============================================================\n");
    printf("   __  __                  ____        _\n");
    printf("  |  \\/  | ___ _ __  _   _|  _ \\ __ _ | |\n");
    printf("  | |\\/| |/ _ \\ '_ \\| | | | |_) / _` || |\n");
    printf("  | |  | |  __/ | | | |_| |  __/ (_| || |\n");
    printf("  |_|  |_|\\___|_| |_|\\__,_|_|   \\__,_||_|\n");
    printf("============================================================\n");
    if (useColor) {
        printf("%s%s", UI_COLOR_RESET, UI_COLOR_MAGENTA);
    }

    const char *tagline = "  Restaurant Management & Order Tracking System\n\n";
    if (interactive) {
        printTypewriter(tagline, 18000000L);
    } else {
        printf("%s", tagline);
    }

    if (useColor) {
        printf("%s", UI_COLOR_RESET);
    }
}

bool uiReadLine(const char *prompt, char *buf, size_t size) {
    if (buf == NULL || size == 0) {
        return false;
    }

    if (prompt != NULL) {
        printf("%s", prompt);
        fflush(stdout);
    }

    if (fgets(buf, (int)size, stdin) == NULL) {
        return false;
    }

    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
        len--;
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    /* Trim leading and trailing whitespace */
    size_t start = 0;
    while (start < len && isspace((unsigned char)buf[start])) {
        start++;
    }
    size_t end = len;
    while (end > start && isspace((unsigned char)buf[end - 1])) {
        end--;
    }

    if (start > 0) {
        memmove(buf, buf + start, end - start);
    }
    buf[end - start] = '\0';
    return true;
}

bool uiReadInt(const char *prompt, int *outValue) {
    char line[128];

    while (true) {
        if (!uiReadLine(prompt, line, sizeof(line))) {
            return false;
        }
        if (line[0] == '\0') {
            printf("Please enter a valid integer.\n");
            continue;
        }

        char *endPtr = NULL;
        errno = 0;
        long val = strtol(line, &endPtr, 10);
        if (errno != 0 || endPtr == line || *endPtr != '\0' ||
            val < INT_MIN || val > INT_MAX) {
            printf("Invalid number '%s'. Please try again.\n", line);
            continue;
        }

        *outValue = (int)val;
        return true;
    }
}

bool uiReadDouble(const char *prompt, double *outValue) {
    char line[128];

    while (true) {
        if (!uiReadLine(prompt, line, sizeof(line))) {
            return false;
        }
        if (line[0] == '\0') {
            printf("Please enter a valid number.\n");
            continue;
        }

        char *endPtr = NULL;
        errno = 0;
        double val = strtod(line, &endPtr);
        if (errno != 0 || endPtr == line || *endPtr != '\0') {
            printf("Invalid decimal value '%s'. Please try again.\n", line);
            continue;
        }

        *outValue = val;
        return true;
    }
}

bool uiContainsIgnoreCase(const char *haystack, const char *needle) {
    if (haystack == NULL || needle == NULL) {
        return false;
    }
    if (needle[0] == '\0') {
        return true;
    }

    for (size_t i = 0; haystack[i] != '\0'; i++) {
        size_t j = 0;
        while (needle[j] != '\0' && haystack[i + j] != '\0') {
            unsigned char h = (unsigned char)haystack[i + j];
            unsigned char n = (unsigned char)needle[j];
            if (tolower(h) != tolower(n)) {
                break;
            }
            j++;
        }
        if (needle[j] == '\0') {
            return true;
        }
    }
    return false;
}
