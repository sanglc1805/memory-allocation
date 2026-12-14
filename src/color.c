#include "color.h"

#include <stdio.h>
#include <unistd.h>

static const char *ansi_or_empty(const char *code)
{
    return isatty(STDOUT_FILENO) != 0 ? code : "";
}

const char *color_reset(void) { return ansi_or_empty("\033[0m"); }
const char *color_red(void) { return ansi_or_empty("\033[31m"); }
const char *color_green(void) { return ansi_or_empty("\033[32m"); }
const char *color_yellow(void) { return ansi_or_empty("\033[33m"); }
const char *color_blue(void) { return ansi_or_empty("\033[34m"); }
const char *color_cyan(void) { return ansi_or_empty("\033[36m"); }
const char *color_bold(void) { return ansi_or_empty("\033[1m"); }
