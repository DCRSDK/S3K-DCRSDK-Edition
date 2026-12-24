/* Minimal target-port replacements for the two hooks used by this backend.
 * Set AUDIO_BANK_PATH for your filesystem. Route reports to your own retained
 * on-screen diagnostics when no console exists. Do not link runtime.c as well.
 * These hooks do not initialize sound or implement the receiving game's driver. */
#include "runtime.h"
#include <stdio.h>

#ifndef AUDIO_BANK_PATH
#define AUDIO_BANK_PATH "/cd/fm.bank"
#endif

const char *chaotix_dc_bank_path(void)
{
    return AUDIO_BANK_PATH;
}

void chaotix_dc_report(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    vfprintf(stderr, format, arguments);
    va_end(arguments);
}
