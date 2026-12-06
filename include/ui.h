#ifndef MENUPAL_UI_H
#define MENUPAL_UI_H

#include <stdbool.h>
#include <stddef.h>

#define UI_COLOR_RESET "\033[0m"
#define UI_COLOR_BLUE "\033[0;34m"
#define UI_COLOR_CYAN "\033[0;36m"
#define UI_COLOR_GREEN "\033[0;32m"
#define UI_COLOR_YELLOW "\033[0;33m"
#define UI_COLOR_MAGENTA "\033[0;35m"
#define UI_COLOR_RED "\033[0;31m"
#define UI_COLOR_BOLD "\033[1m"

/** Returns true if ANSI color output should be used on stdout. */
bool uiShouldUseColor(void);

/** Prints the MenuPal welcome banner (animates tagline only on interactive TTY). */
void uiPrintBanner(bool useColor);

/**
 * Reads a trimmed line of input from stdin safely.
 * Returns false on EOF.
 */
bool uiReadLine(const char *prompt, char *buf, size_t size);

/**
 * Reads a valid integer from stdin, re-prompting on malformed input.
 * Returns false on EOF.
 */
bool uiReadInt(const char *prompt, int *outValue);

/**
 * Reads a valid floating-point number from stdin, re-prompting on malformed input.
 * Returns false on EOF.
 */
bool uiReadDouble(const char *prompt, double *outValue);

/** Portable case-insensitive substring check. */
bool uiContainsIgnoreCase(const char *haystack, const char *needle);

#endif /* MENUPAL_UI_H */
