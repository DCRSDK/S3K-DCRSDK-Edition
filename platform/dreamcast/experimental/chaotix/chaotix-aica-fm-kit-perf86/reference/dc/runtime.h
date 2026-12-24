#ifndef CHAOTIX_DC_RUNTIME_H
#define CHAOTIX_DC_RUNTIME_H

#include <stdbool.h>
#include <stdarg.h>

/* Selected once, before any game assets are loaded. */
bool chaotix_dc_find_filesystem(void);
bool chaotix_dc_console_available(void);
bool chaotix_dc_disc_filesystem(void);
const char *chaotix_dc_filesystem(void);
const char *chaotix_dc_rom_path(void);
const char *chaotix_dc_bank_path(void);
const char *chaotix_dc_save_path(void);

/* Keep the current operation's diagnostics independently of game allocations. */
void chaotix_dc_report(const char *format, ...) __attribute__((format(printf, 1, 2)));
void chaotix_dc_vreport(const char *format, va_list arguments);
void chaotix_dc_begin_frame(
    unsigned scene, unsigned frame, unsigned attraction, unsigned level, unsigned time_of_day);
unsigned chaotix_dc_failure_pages(void);
void chaotix_dc_failure_line(unsigned page, unsigned row, int result, char line[49]);

#endif
